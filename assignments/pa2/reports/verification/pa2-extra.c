#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syscall.h>

static char command[4096];

static void
check (int condition, const char *what)
{
  if (!condition)
    {
      printf ("EXTRA FAIL: %s\n", what);
      exit (1);
    }
}

static void
expect_exit (const char *cmd, int status)
{
  pid_t pid = exec (cmd);
  check (pid > 0, "exec supplemental child");
  check (wait (pid) == status, cmd);
}

static int
exists (const char *name)
{
  int fd = open (name);
  if (fd < 0)
    return 0;
  close (fd);
  return 1;
}

static void
await_file (const char *name)
{
  int i;
  for (i = 0; i < 100000; i++)
    if (exists (name))
      return;
  check (0, name);
}

int
main (int argc, char **argv)
{
  int fd;
  if (argc > 1)
    {
      if (!strcmp (argv[1], "ro"))
        {
          fd = open ("xdata");
          check (fd > 1, "open read-only destination child");
          read (fd, (void *) main, 1);
          exit (91);
        }
      if (!strcmp (argv[1], "wrap-read"))
        {
          char byte;
          fd = open ("xdata");
          check (fd > 1, "open wrapping read child");
          read (fd, &byte, 0xffffffffu);
          exit (92);
        }
      if (!strcmp (argv[1], "wrap-write"))
        {
          write (1, (const void *) 0xbffffff0u, 64);
          exit (93);
        }
      if (!strcmp (argv[1], "args"))
        {
          int n = atoi (argv[2]), i;
          check (argc == n + 3, "large argc value");
          for (i = 0; i < n; i++)
            check (!strcmp (argv[i + 3], "x"), "large argv order/content");
          check (argv[argc] == NULL, "argv NULL sentinel");
          return 42;
        }
      if (!strcmp (argv[1], "parent"))
        {
          pid_t child = exec ("pa2-extra orphan");
          check (child > 0, "create orphan");
          return child;
        }
      if (!strcmp (argv[1], "orphan"))
        {
          await_file ("xgate");
          check (create ("xdone", 0), "orphan runs after parent exit");
          return 17;
        }
      check (0, "unknown supplemental mode");
    }

  remove ("xdata");
  remove ("xgate");
  remove ("xdone");
  remove ("xbig");
  check (create ("xdata", 8), "create supplemental file");
  fd = open ("xdata");
  check (fd > 1, "open supplemental file");
  check (write (fd, "abcdefg", 8) == 8, "initialize supplemental file");

  expect_exit ("pa2-extra ro", -1);
  printf ("EXTRA PASS readonly destination\n");

  expect_exit ("pa2-extra wrap-read", -1);
  expect_exit ("pa2-extra wrap-write", -1);
  printf ("EXTRA PASS invalid full-span arithmetic\n");

  check (read (fd, NULL, 0) == 0, "zero read with NULL");
  check (write (fd, NULL, 0) == 0, "zero file write with NULL");
  check (read (0, NULL, 0) == 0, "zero stdin read must not block");
  check (write (1, NULL, 0) == 0, "zero console write with NULL");
  check (tell (fd) == 8, "zero operation preserves position");
  printf ("EXTRA PASS zero-size NULL buffers\n");

  check (!create ("xbig", 0xffffffffu), "unsigned create size guard");
  seek (fd, 0xffffffffu);
  check (tell (fd) == 8, "unsupported seek leaves position unchanged");
  seek (fd, 0x7fffffffu);
  check (tell (fd) == 0x7fffffffu, "maximum supported seek");
  check (read (fd, command, 1) == 0, "read after maximum seek is EOF");
  check (write (fd, "x", 1) == 0, "write after EOF does not grow file");
  close (fd);
  printf ("EXTRA PASS signed filesystem boundaries\n");

  {
    int i;
    strlcpy (command, "pa2-extra args 500", sizeof command);
    for (i = 0; i < 500; i++)
      strlcat (command, " x", sizeof command);
    expect_exit (command, 42);
    strlcpy (command, "pa2-extra args 900", sizeof command);
    for (i = 0; i < 900; i++)
      strlcat (command, " x", sizeof command);
    check (exec (command) == -1, "oversized argv stack rejected");
  }
  printf ("EXTRA PASS argument-count and stack budget\n");

  {
    pid_t parent = exec ("pa2-extra parent");
    pid_t grandchild;
    check (parent > 0, "exec parent");
    grandchild = wait (parent);
    check (grandchild > 0, "parent returned grandchild pid");
    check (wait (grandchild) == -1, "grandchildren are not adopted");
    check (create ("xgate", 0), "release orphan after parent exit");
    await_file ("xdone");
  }
  printf ("EXTRA PASS orphan execution and direct-child wait\n");
  printf ("EXTRA ALL 6 GROUPS PASSED\n");
  return 0;
}
