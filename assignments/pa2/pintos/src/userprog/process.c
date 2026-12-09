#include "userprog/process.h"
#include <debug.h>
#include <inttypes.h>
#include <round.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "userprog/gdt.h"
#include "userprog/pagedir.h"
#include "userprog/tss.h"
#include "userprog/syscall.h"
#include "filesys/directory.h"
#include "filesys/file.h"
#include "filesys/filesys.h"
#include "threads/flags.h"
#include "threads/init.h"
#include "threads/interrupt.h"
#include "threads/malloc.h"
#include "threads/synch.h"
#include "threads/palloc.h"
#include "threads/thread.h"
#include "threads/vaddr.h"

/* A record outlives either thread until both owners have released it. */
struct child_status
  {
    tid_t pid;
    bool load_ok;
    bool load_reported;
    int exit_status;
    struct semaphore load_done;
    struct semaphore exit_done;
    struct lock ref_lock;
    unsigned refs;
    struct list_elem elem;
  };

struct process_start
  {
    char *command_page;
    struct child_status *status;
  };

static thread_func start_process NO_RETURN;
static bool load (const char *file_name, void (**eip) (void), void **esp);
static bool build_arguments (void **esp, char **argv, size_t argc);

static void
status_put (struct child_status *status)
{
  bool last;
  lock_acquire (&status->ref_lock);
  ASSERT (status->refs > 0);
  last = --status->refs == 0;
  lock_release (&status->ref_lock);
  if (last)
    free (status);
}

/* FILE_NAME is a bounded kernel string.  Return only after the child
   has either prepared its complete user image or cleaned up a failure. */
tid_t
process_execute (const char *file_name)
{
  struct child_status *status;
  struct process_start *start;
  char *command;
  const char *name;
  char short_name[16];
  size_t len, n;
  tid_t tid;

  if (file_name == NULL || (len = strnlen (file_name, PGSIZE)) == PGSIZE)
    return TID_ERROR;
  name = file_name;
  while (*name == ' ')
    name++;
  if (*name == '\0')
    return TID_ERROR;
  for (n = 0; name[n] != '\0' && name[n] != ' '
              && n < sizeof short_name - 1; n++)
    short_name[n] = name[n];
  short_name[n] = '\0';

  command = palloc_get_page (0);
  if (command == NULL)
    return TID_ERROR;
  memcpy (command, file_name, len + 1);
  status = malloc (sizeof *status);
  start = malloc (sizeof *start);
  if (status == NULL || start == NULL)
    {
      palloc_free_page (command);
      free (status);
      free (start);
      return TID_ERROR;
    }
  status->pid = TID_ERROR;
  status->load_ok = false;
  status->load_reported = false;
  status->exit_status = -1;
  sema_init (&status->load_done, 0);
  sema_init (&status->exit_done, 0);
  lock_init (&status->ref_lock);
  status->refs = 2;
  start->command_page = command;
  start->status = status;
  list_push_back (&thread_current ()->children, &status->elem);
  tid = thread_create (short_name, PRI_DEFAULT, start_process, start);
  if (tid == TID_ERROR)
    {
      list_remove (&status->elem);
      palloc_free_page (command);
      free (start);
      free (status);
      return TID_ERROR;
    }
  sema_down (&status->load_done);
  if (!status->load_ok)
    {
      list_remove (&status->elem);
      status_put (status);
      return TID_ERROR;
    }
  return tid;
}

static void
start_process (void *start_)
{
  struct process_start *start = start_;
  struct thread *cur = thread_current ();
  struct intr_frame if_;
  char *command = start->command_page;
  char **argv = NULL;
  char *token, *save;
  const char *scan;
  size_t argc = 0, string_bytes = 0, count = 0, padding, needed;
  bool success = false;

  cur->own_status = start->status;
  cur->own_status->pid = thread_tid ();
  cur->is_user_process = true;
  free (start);

  /* Count without modifying the command; tokenize only once below. */
  scan = command;
  while (*scan != '\0')
    {
      const char *begin;
      while (*scan == ' ')
        scan++;
      if (*scan == '\0')
        break;
      begin = scan;
      while (*scan != '\0' && *scan != ' ')
        scan++;
      argc++;
      string_bytes += scan - begin + 1;
    }
  padding = (4 - string_bytes % 4) % 4;
  needed = string_bytes + padding + 4 * (argc + 1) + 12;
  if (argc == 0 || needed > PGSIZE)
    goto done;
  argv = malloc (argc * sizeof *argv);
  if (argv == NULL)
    goto done;
  for (token = strtok_r (command, " ", &save); token != NULL;
       token = strtok_r (NULL, " ", &save))
    argv[count++] = token;
  ASSERT (count == argc);
  cur->process_name = malloc (strlen (argv[0]) + 1);
  if (cur->process_name == NULL)
    goto done;
  strlcpy (cur->process_name, argv[0], strlen (argv[0]) + 1);

  memset (&if_, 0, sizeof if_);
  if_.gs = if_.fs = if_.es = if_.ds = if_.ss = SEL_UDSEG;
  if_.cs = SEL_UCSEG;
  if_.eflags = FLAG_IF | FLAG_MBS;
  success = load (argv[0], &if_.eip, &if_.esp)
            && build_arguments (&if_.esp, argv, argc);

 done:
  free (argv);
  palloc_free_page (command);
  if (!success)
    thread_exit ();

  cur->own_status->load_ok = true;
  cur->own_status->load_reported = true;
  sema_up (&cur->own_status->load_done);
  asm volatile ("movl %0, %%esp; jmp intr_exit" : : "g" (&if_) : "memory");
  NOT_REACHED ();
}

int
process_wait (tid_t child_tid)
{
  struct list *children = &thread_current ()->children;
  struct list_elem *e;
  for (e = list_begin (children); e != list_end (children); e = list_next (e))
    {
      struct child_status *status = list_entry (e, struct child_status, elem);
      if (status->pid == child_tid)
        {
          int result;
          list_remove (e);
          sema_down (&status->exit_done);
          result = status->exit_status;
          status_put (status);
          return result;
        }
    }
  return -1;
}

void
process_terminate (int status)
{
  thread_current ()->exit_status = status;
  thread_exit ();
  NOT_REACHED ();
}

void
process_exit (void)
{
  struct thread *cur = thread_current ();
  struct child_status *status = cur->own_status;
  uint32_t *pd;

  if (cur->is_user_process && cur->process_name != NULL)
    printf ("%s: exit(%d)\n", cur->process_name, cur->exit_status);
  cur->is_user_process = false;
  syscall_close_files ();
  if (cur->executable != NULL)
    {
      lock_acquire (&filesys_lock);
      file_close (cur->executable);
      lock_release (&filesys_lock);
      cur->executable = NULL;
    }
  while (!list_empty (&cur->children))
    {
      struct child_status *child = list_entry (list_pop_front (&cur->children),
                                                struct child_status, elem);
      status_put (child);
    }
  free (cur->process_name);
  cur->process_name = NULL;
  pd = cur->pagedir;
  if (pd != NULL)
    {
      cur->pagedir = NULL;
      pagedir_activate (NULL);
      pagedir_destroy (pd);
    }

  cur->own_status = NULL;
  if (status != NULL)
    {
      status->exit_status = cur->exit_status;
      sema_up (&status->exit_done);
      if (!status->load_reported)
        {
          status->load_ok = false;
          status->load_reported = true;
          sema_up (&status->load_done);
        }
      status_put (status);
    }
}

/* Sets up the CPU for running user code in the current
   thread.
   This function is called on every context switch. */
void
process_activate (void)
{
  struct thread *t = thread_current ();

  /* Activate thread's page tables. */
  pagedir_activate (t->pagedir);

  /* Set thread's kernel stack for use in processing
     interrupts. */
  tss_update ();
}

/* We load ELF binaries.  The following definitions are taken
   from the ELF specification, [ELF1], more-or-less verbatim.  */

/* ELF types.  See [ELF1] 1-2. */
typedef uint32_t Elf32_Word, Elf32_Addr, Elf32_Off;
typedef uint16_t Elf32_Half;

/* For use with ELF types in printf(). */
#define PE32Wx PRIx32   /* Print Elf32_Word in hexadecimal. */
#define PE32Ax PRIx32   /* Print Elf32_Addr in hexadecimal. */
#define PE32Ox PRIx32   /* Print Elf32_Off in hexadecimal. */
#define PE32Hx PRIx16   /* Print Elf32_Half in hexadecimal. */

/* Executable header.  See [ELF1] 1-4 to 1-8.
   This appears at the very beginning of an ELF binary. */
struct Elf32_Ehdr
  {
    unsigned char e_ident[16];
    Elf32_Half    e_type;
    Elf32_Half    e_machine;
    Elf32_Word    e_version;
    Elf32_Addr    e_entry;
    Elf32_Off     e_phoff;
    Elf32_Off     e_shoff;
    Elf32_Word    e_flags;
    Elf32_Half    e_ehsize;
    Elf32_Half    e_phentsize;
    Elf32_Half    e_phnum;
    Elf32_Half    e_shentsize;
    Elf32_Half    e_shnum;
    Elf32_Half    e_shstrndx;
  };

/* Program header.  See [ELF1] 2-2 to 2-4.
   There are e_phnum of these, starting at file offset e_phoff
   (see [ELF1] 1-6). */
struct Elf32_Phdr
  {
    Elf32_Word p_type;
    Elf32_Off  p_offset;
    Elf32_Addr p_vaddr;
    Elf32_Addr p_paddr;
    Elf32_Word p_filesz;
    Elf32_Word p_memsz;
    Elf32_Word p_flags;
    Elf32_Word p_align;
  };

/* Values for p_type.  See [ELF1] 2-3. */
#define PT_NULL    0            /* Ignore. */
#define PT_LOAD    1            /* Loadable segment. */
#define PT_DYNAMIC 2            /* Dynamic linking info. */
#define PT_INTERP  3            /* Name of dynamic loader. */
#define PT_NOTE    4            /* Auxiliary info. */
#define PT_SHLIB   5            /* Reserved. */
#define PT_PHDR    6            /* Program header table. */
#define PT_STACK   0x6474e551   /* Stack segment. */

/* Flags for p_flags.  See [ELF3] 2-3 and 2-4. */
#define PF_X 1          /* Executable. */
#define PF_W 2          /* Writable. */
#define PF_R 4          /* Readable. */

static bool setup_stack (void **esp);
static bool validate_segment (const struct Elf32_Phdr *, struct file *);
static bool load_segment (struct file *file, off_t ofs, uint8_t *upage,
                          uint32_t read_bytes, uint32_t zero_bytes,
                          bool writable);

/* Loads an ELF executable from FILE_NAME into the current thread.
   Stores the executable's entry point into *EIP
   and its initial stack pointer into *ESP.
   Returns true if successful, false otherwise. */
bool
load (const char *file_name, void (**eip) (void), void **esp) 
{
  struct thread *t = thread_current ();
  struct Elf32_Ehdr ehdr;
  struct file *file = NULL;
  off_t file_ofs;
  bool success = false;
  int i;

  /* Allocate and activate page directory. */
  t->pagedir = pagedir_create ();
  if (t->pagedir == NULL)
    return false;
  process_activate ();

  /* Opening and denying writes are one filesystem operation. */
  lock_acquire (&filesys_lock);
  file = filesys_open (file_name);
  if (file == NULL) 
    {
      printf ("load: %s: open failed\n", file_name);
      goto done; 
    }

  file_deny_write (file);
  t->executable = file;

  /* Read and verify executable header. */
  if (file_read (file, &ehdr, sizeof ehdr) != sizeof ehdr
      || memcmp (ehdr.e_ident, "\177ELF\1\1\1", 7)
      || ehdr.e_type != 2
      || ehdr.e_machine != 3
      || ehdr.e_version != 1
      || ehdr.e_phentsize != sizeof (struct Elf32_Phdr)
      || ehdr.e_phnum > 1024) 
    {
      printf ("load: %s: error loading executable\n", file_name);
      goto done; 
    }

  /* Read program headers. */
  file_ofs = ehdr.e_phoff;
  for (i = 0; i < ehdr.e_phnum; i++) 
    {
      struct Elf32_Phdr phdr;

      if (file_ofs < 0 || file_ofs > file_length (file))
        goto done;
      file_seek (file, file_ofs);

      if (file_read (file, &phdr, sizeof phdr) != sizeof phdr)
        goto done;
      file_ofs += sizeof phdr;
      switch (phdr.p_type) 
        {
        case PT_NULL:
        case PT_NOTE:
        case PT_PHDR:
        case PT_STACK:
        default:
          /* Ignore this segment. */
          break;
        case PT_DYNAMIC:
        case PT_INTERP:
        case PT_SHLIB:
          goto done;
        case PT_LOAD:
          if (validate_segment (&phdr, file)) 
            {
              bool writable = (phdr.p_flags & PF_W) != 0;
              uint32_t file_page = phdr.p_offset & ~PGMASK;
              uint32_t mem_page = phdr.p_vaddr & ~PGMASK;
              uint32_t page_offset = phdr.p_vaddr & PGMASK;
              uint32_t read_bytes, zero_bytes;
              if (phdr.p_filesz > 0)
                {
                  /* Normal segment.
                     Read initial part from disk and zero the rest. */
                  read_bytes = page_offset + phdr.p_filesz;
                  zero_bytes = (ROUND_UP (page_offset + phdr.p_memsz, PGSIZE)
                                - read_bytes);
                }
              else 
                {
                  /* Entirely zero.
                     Don't read anything from disk. */
                  read_bytes = 0;
                  zero_bytes = ROUND_UP (page_offset + phdr.p_memsz, PGSIZE);
                }
              if (!load_segment (file, file_page, (void *) mem_page,
                                 read_bytes, zero_bytes, writable))
                goto done;
            }
          else
            goto done;
          break;
        }
    }

  /* An entry point must refer to memory supplied by the executable. */
  if (!is_user_vaddr ((void *) ehdr.e_entry)
      || pagedir_get_page (t->pagedir, (void *) ehdr.e_entry) == NULL)
    goto done;

  /* Set up stack. */
  if (!setup_stack (esp))
    goto done;

  /* Start address. */
  *eip = (void (*) (void)) ehdr.e_entry;

  success = true;

 done:
  /* The process retains the executable until its common exit path. */
  lock_release (&filesys_lock);
  return success;
}

/* load() helpers. */

static bool install_page (void *upage, void *kpage, bool writable);

/* Checks whether PHDR describes a valid, loadable segment in
   FILE and returns true if so, false otherwise. */
static bool
validate_segment (const struct Elf32_Phdr *phdr, struct file *file) 
{
  /* p_offset and p_vaddr must have the same page offset. */
  if ((phdr->p_offset & PGMASK) != (phdr->p_vaddr & PGMASK)) 
    return false; 

  /* p_offset must point within FILE. */
  if (phdr->p_offset > (Elf32_Off) file_length (file)) 
    return false;

  /* p_memsz must be at least as big as p_filesz. */
  if (phdr->p_memsz < phdr->p_filesz) 
    return false; 

  /* The segment must not be empty. */
  if (phdr->p_memsz == 0)
    return false;
  
  /* The virtual memory region must both start and end within the
     user address space range. */
  if (!is_user_vaddr ((void *) phdr->p_vaddr))
    return false;
  if (!is_user_vaddr ((void *) (phdr->p_vaddr + phdr->p_memsz)))
    return false;

  /* The region cannot "wrap around" across the kernel virtual
     address space. */
  if (phdr->p_vaddr + phdr->p_memsz < phdr->p_vaddr)
    return false;

  /* Disallow mapping page 0.
     Not only is it a bad idea to map page 0, but if we allowed
     it then user code that passed a null pointer to system calls
     could quite likely panic the kernel by way of null pointer
     assertions in memcpy(), etc. */
  if (phdr->p_vaddr < PGSIZE)
    return false;

  /* It's okay. */
  return true;
}

/* Loads a segment starting at offset OFS in FILE at address
   UPAGE.  In total, READ_BYTES + ZERO_BYTES bytes of virtual
   memory are initialized, as follows:

        - READ_BYTES bytes at UPAGE must be read from FILE
          starting at offset OFS.

        - ZERO_BYTES bytes at UPAGE + READ_BYTES must be zeroed.

   The pages initialized by this function must be writable by the
   user process if WRITABLE is true, read-only otherwise.

   Return true if successful, false if a memory allocation error
   or disk read error occurs. */
static bool
load_segment (struct file *file, off_t ofs, uint8_t *upage,
              uint32_t read_bytes, uint32_t zero_bytes, bool writable) 
{
  ASSERT ((read_bytes + zero_bytes) % PGSIZE == 0);
  ASSERT (pg_ofs (upage) == 0);
  ASSERT (ofs % PGSIZE == 0);

  file_seek (file, ofs);
  while (read_bytes > 0 || zero_bytes > 0) 
    {
      /* Calculate how to fill this page.
         We will read PAGE_READ_BYTES bytes from FILE
         and zero the final PAGE_ZERO_BYTES bytes. */
      size_t page_read_bytes = read_bytes < PGSIZE ? read_bytes : PGSIZE;
      size_t page_zero_bytes = PGSIZE - page_read_bytes;

      /* Get a page of memory. */
      uint8_t *kpage = palloc_get_page (PAL_USER);
      if (kpage == NULL)
        return false;

      /* Load this page. */
      if (file_read (file, kpage, page_read_bytes) != (int) page_read_bytes)
        {
          palloc_free_page (kpage);
          return false; 
        }
      memset (kpage + page_read_bytes, 0, page_zero_bytes);

      /* Add the page to the process's address space. */
      if (!install_page (upage, kpage, writable)) 
        {
          palloc_free_page (kpage);
          return false; 
        }

      /* Advance. */
      read_bytes -= page_read_bytes;
      zero_bytes -= page_zero_bytes;
      upage += PGSIZE;
    }
  return true;
}

/* Create a minimal stack by mapping a zeroed page at the top of
   user virtual memory. */
static bool
setup_stack (void **esp) 
{
  uint8_t *kpage;
  bool success = false;

  kpage = palloc_get_page (PAL_USER | PAL_ZERO);
  if (kpage != NULL) 
    {
      success = install_page (((uint8_t *) PHYS_BASE) - PGSIZE, kpage, true);
      if (success)
        *esp = PHYS_BASE;
      else
        palloc_free_page (kpage);
    }
  return success;
}

/* The top stack page is already mapped and writable. */
static bool
stack_push (void **esp, const void *source, size_t size)
{
  uintptr_t bottom = (uintptr_t) PHYS_BASE - PGSIZE;
  uintptr_t sp = (uintptr_t) *esp;
  if (sp < bottom || size > sp - bottom)
    return false;
  sp -= size;
  memcpy ((void *) sp, source, size);
  *esp = (void *) sp;
  return true;
}

static bool
build_arguments (void **esp, char **argv, size_t argc)
{
  size_t i, padding;
  uint32_t zero = 0;
  int argc_word = argc;
  char **user_argv;

  for (i = argc; i-- > 0; )
    {
      if (!stack_push (esp, argv[i], strlen (argv[i]) + 1))
        return false;
      argv[i] = *esp;
    }
  padding = (uintptr_t) *esp % 4;
  if (!stack_push (esp, &zero, padding)
      || !stack_push (esp, &zero, sizeof zero))
    return false;
  for (i = argc; i-- > 0; )
    if (!stack_push (esp, &argv[i], sizeof argv[i]))
      return false;
  user_argv = *esp;
  return stack_push (esp, &user_argv, sizeof user_argv)
         && stack_push (esp, &argc_word, sizeof argc_word)
         && stack_push (esp, &zero, sizeof zero);
}

/* Adds a mapping from user virtual address UPAGE to kernel
   virtual address KPAGE to the page table.
   If WRITABLE is true, the user process may modify the page;
   otherwise, it is read-only.
   UPAGE must not already be mapped.
   KPAGE should probably be a page obtained from the user pool
   with palloc_get_page().
   Returns true on success, false if UPAGE is already mapped or
   if memory allocation fails. */
static bool
install_page (void *upage, void *kpage, bool writable)
{
  struct thread *t = thread_current ();

  /* Verify that there's not already a page at that virtual
     address, then map our page there. */
  return (pagedir_get_page (t->pagedir, upage) == NULL
          && pagedir_set_page (t->pagedir, upage, kpage, writable));
}
