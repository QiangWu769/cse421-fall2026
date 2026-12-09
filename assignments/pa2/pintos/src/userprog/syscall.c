#include "userprog/syscall.h"
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <syscall-nr.h>
#include "devices/input.h"
#include "devices/shutdown.h"
#include "filesys/directory.h"
#include "filesys/file.h"
#include "filesys/filesys.h"
#include "threads/interrupt.h"
#include "threads/malloc.h"
#include "threads/palloc.h"
#include "threads/thread.h"
#include "threads/vaddr.h"
#include "userprog/pagedir.h"
#include "userprog/process.h"

struct fd_entry
  {
    int fd;
    struct file *file;
    struct list_elem elem;
  };

struct lock filesys_lock;

static void syscall_handler (struct intr_frame *);

/* Bounds checks precede page-table lookup and integer address arithmetic. */
static bool
user_range (const void *buffer, size_t size)
{
  uintptr_t start = (uintptr_t) buffer;
  return size == 0 || (start != 0 && start < (uintptr_t) PHYS_BASE
                       && size <= (uintptr_t) PHYS_BASE - start);
}

static bool
check_buffer (const void *buffer, size_t size, bool write)
{
  uintptr_t address = (uintptr_t) buffer;
  if (!user_range (buffer, size))
    return false;
  while (size > 0)
    {
      size_t part = PGSIZE - pg_ofs ((void *) address);
      if (part > size)
        part = size;
      if (pagedir_user_page (thread_current ()->pagedir,
                             (void *) address, write) == NULL)
        return false;
      address += part;
      size -= part;
    }
  return true;
}

/* The process has one thread and no VM eviction, so its mappings remain
   stable between the full-buffer check and these page-fragment copies. */
static bool
copy_user (void *kernel, void *user, size_t size, bool to_user)
{
  uintptr_t address = (uintptr_t) user;
  uint8_t *bytes = kernel;
  if (!user_range (user, size))
    return false;
  while (size > 0)
    {
      size_t part = PGSIZE - pg_ofs ((void *) address);
      void *alias = pagedir_user_page (thread_current ()->pagedir,
                                      (void *) address, to_user);
      if (alias == NULL)
        return false;
      if (part > size)
        part = size;
      if (to_user)
        memcpy (alias, bytes, part);
      else
        memcpy (bytes, alias, part);
      bytes += part;
      address += part;
      size -= part;
    }
  return true;
}

/* A missing terminator within one page is an ordinary length failure.
   An invalid address instead kills the caller after freeing the copy. */
static char *
copy_string (const char *user)
{
  char *copy;
  size_t length = 0;
  uintptr_t address = (uintptr_t) user;

  if (!user_range (user, 1))
    process_terminate (-1);
  copy = palloc_get_page (0);
  if (copy == NULL)
    return NULL;
  while (length < PGSIZE)
    {
      const char *alias;
      const char *end;
      size_t part = PGSIZE - pg_ofs ((void *) address);
      if (part > PGSIZE - length)
        part = PGSIZE - length;
      if (!user_range ((void *) address, part)
          || (alias = pagedir_user_page (thread_current ()->pagedir,
                                         (void *) address, false)) == NULL)
        {
          palloc_free_page (copy);
          process_terminate (-1);
        }
      end = memchr (alias, '\0', part);
      if (end != NULL)
        {
          memcpy (copy + length, alias, end - alias + 1);
          return copy;
        }
      memcpy (copy + length, alias, part);
      address += part;
      length += part;
    }
  palloc_free_page (copy);
  return NULL;
}

static struct fd_entry *
find_fd (int fd)
{
  struct list_elem *e;
  struct list *files = &thread_current ()->open_files;
  for (e = list_begin (files); e != list_end (files); e = list_next (e))
    {
      struct fd_entry *entry = list_entry (e, struct fd_entry, elem);
      if (entry->fd == fd)
        return entry;
    }
  return NULL;
}

static int
open_file (const char *name)
{
  struct thread *t = thread_current ();
  struct fd_entry *entry;
  struct file *file;

  if (t->next_fd > INT_MAX)
    return -1;
  entry = malloc (sizeof *entry);
  if (entry == NULL)
    return -1;
  lock_acquire (&filesys_lock);
  file = filesys_open (name);
  lock_release (&filesys_lock);
  if (file == NULL)
    {
      free (entry);
      return -1;
    }
  entry->file = file;
  entry->fd = (int) t->next_fd++;
  list_push_back (&t->open_files, &entry->elem);
  return entry->fd;
}

static void
close_file (int fd)
{
  struct fd_entry *entry = find_fd (fd);
  if (entry != NULL)
    {
      list_remove (&entry->elem);
      lock_acquire (&filesys_lock);
      file_close (entry->file);
      lock_release (&filesys_lock);
      free (entry);
    }
}

void
syscall_close_files (void)
{
  struct list *files = &thread_current ()->open_files;
  lock_acquire (&filesys_lock);
  while (!list_empty (files))
    {
      struct fd_entry *entry = list_entry (list_pop_front (files),
                                           struct fd_entry, elem);
      file_close (entry->file);
      free (entry);
    }
  lock_release (&filesys_lock);
}

static int
transfer (int fd, void *buffer, unsigned size, bool write)
{
  struct fd_entry *entry = find_fd (fd);
  uint8_t *bounce;
  unsigned done = 0;

  if (entry == NULL && fd != (write ? 1 : 0))
    return -1;
  if (size == 0)
    return 0;
  if (!check_buffer (buffer, size, !write))
    process_terminate (-1);
  bounce = palloc_get_page (0);
  if (bounce == NULL)
    return -1;

  while (done < size)
    {
      unsigned part = size - done;
      int count;
      void *user = (void *) ((uintptr_t) buffer + done);
      if (part > PGSIZE)
        part = PGSIZE;
      if (write)
        {
          if (!copy_user (bounce, user, part, false))
            goto invalid;
          if (fd == 1)
            {
              putbuf ((char *) bounce, part);
              count = (int) part;
            }
          else
            {
              lock_acquire (&filesys_lock);
              count = file_write (entry->file, bounce, (off_t) part);
              lock_release (&filesys_lock);
            }
        }
      else
        {
          if (fd == 0)
            {
              unsigned i;
              for (i = 0; i < part; i++)
                bounce[i] = input_getc ();
              count = (int) part;
            }
          else
            {
              lock_acquire (&filesys_lock);
              count = file_read (entry->file, bounce, (off_t) part);
              lock_release (&filesys_lock);
            }
          if (count > 0 && !copy_user (bounce, user, (size_t) count, true))
            goto invalid;
        }
      if (count < 0)
        {
          palloc_free_page (bounce);
          return done == 0 ? -1 : (int) done;
        }
      done += (unsigned) count;
      if ((unsigned) count < part)
        break;
    }
  palloc_free_page (bounce);
  return (int) done;

 invalid:
  palloc_free_page (bounce);
  process_terminate (-1);
}

static bool
create_file (const char *name, unsigned size)
{
  struct file *existing;
  bool success;

  /* inode_create rounds length up to a sector using signed off_t. */
  if (*name == '\0' || strlen (name) > NAME_MAX
      || size > INT_MAX - (BLOCK_SECTOR_SIZE - 1))
    return false;
  lock_acquire (&filesys_lock);
  existing = filesys_open (name);
  if (existing != NULL)
    {
      file_close (existing);
      success = false;
    }
  else
    success = filesys_create (name, (off_t) size);
  lock_release (&filesys_lock);
  return success;
}

void
syscall_init (void)
{
  lock_init (&filesys_lock);
  intr_register_int (0x30, 3, INTR_ON, syscall_handler, "syscall");
}

static void
syscall_handler (struct intr_frame *f)
{
  static const uint8_t arg_counts[] = {0, 1, 1, 1, 2, 1, 1, 1, 3, 3, 2, 1, 1};
  uint32_t number;
  uint32_t args[3] = {0, 0, 0};
  struct fd_entry *entry;
  char *name;

  if (!copy_user (&number, f->esp, sizeof number, false)
      || number >= sizeof arg_counts / sizeof *arg_counts)
    process_terminate (-1);
  if (!copy_user (args, (void *) ((uintptr_t) f->esp + sizeof number),
                  arg_counts[number] * sizeof *args, false))
    process_terminate (-1);

  f->eax = 0;
  switch (number)
    {
    case SYS_HALT:
      shutdown_power_off ();
      NOT_REACHED ();
    case SYS_EXIT:
      process_terminate ((int) args[0]);
    case SYS_EXEC:
      name = copy_string ((const char *) args[0]);
      f->eax = name == NULL ? -1 : process_execute (name);
      if (name != NULL)
        palloc_free_page (name);
      break;
    case SYS_WAIT:
      f->eax = process_wait ((tid_t) args[0]);
      break;
    case SYS_CREATE:
      name = copy_string ((const char *) args[0]);
      f->eax = name != NULL && create_file (name, args[1]);
      if (name != NULL)
        palloc_free_page (name);
      break;
    case SYS_REMOVE:
      name = copy_string ((const char *) args[0]);
      if (name != NULL)
        {
          lock_acquire (&filesys_lock);
          f->eax = filesys_remove (name);
          lock_release (&filesys_lock);
          palloc_free_page (name);
        }
      break;
    case SYS_OPEN:
      name = copy_string ((const char *) args[0]);
      f->eax = name == NULL ? -1 : open_file (name);
      if (name != NULL)
        palloc_free_page (name);
      break;
    case SYS_FILESIZE:
      entry = find_fd ((int) args[0]);
      f->eax = -1;
      if (entry != NULL)
        {
          lock_acquire (&filesys_lock);
          f->eax = file_length (entry->file);
          lock_release (&filesys_lock);
        }
      break;
    case SYS_READ:
      f->eax = transfer ((int) args[0], (void *) args[1], args[2], false);
      break;
    case SYS_WRITE:
      f->eax = transfer ((int) args[0], (void *) args[1], args[2], true);
      break;
    case SYS_SEEK:
      entry = find_fd ((int) args[0]);
      if (entry != NULL && args[1] <= INT_MAX)
        {
          lock_acquire (&filesys_lock);
          file_seek (entry->file, (off_t) args[1]);
          lock_release (&filesys_lock);
        }
      break;
    case SYS_TELL:
      entry = find_fd ((int) args[0]);
      f->eax = -1;
      if (entry != NULL)
        {
          lock_acquire (&filesys_lock);
          f->eax = file_tell (entry->file);
          lock_release (&filesys_lock);
        }
      break;
    case SYS_CLOSE:
      close_file ((int) args[0]);
      break;
    default:
      NOT_REACHED ();
    }
}
