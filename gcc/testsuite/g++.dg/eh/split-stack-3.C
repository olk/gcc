// A signal handler that runs on an alternate stack can catch an exception
// that has left a stack segment.  After that, the interrupted function must
// still be able to get more stack, and to return.
// { dg-do run { target *-*-linux* *-*-gnu* *-*-solaris* *-*-darwin* } }
// { dg-require-effective-target split_stack }
// { dg-options "-fsplit-stack" }

#include <signal.h>
#include <stdlib.h>
#include <string.h>

// Use a noinline function to ensure that the buffer is not removed from
// the stack.
static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

// This needs a stack segment of its own.

static void __attribute__ ((noipa))
large (void)
{
  char buf[100000];

  use_buffer (buf);
  throw 1;
}

// Without the attribute, the handler would run in a stack segment.

static void handler (int) __attribute__ ((no_split_stack));

static void
handler (int)
{
  try
    {
      large ();
    }
  catch (int)
    {
    }
}

// Each recursive call uses 10,000 bytes.

static void
down (int i)
{
  char buf[10000];

  if (i > 0)
    {
      use_buffer (buf);
      down (i - 1);
    }
}

// The buffer does not fit on the initial stack, so the signal interrupts
// a function that runs in a stack segment.

static void __attribute__ ((noipa))
interrupted (void)
{
  char buf[20000];

  use_buffer (buf);
  raise (SIGUSR1);
  down (100);
  use_buffer (buf);
}

// The program's data is at a lower address than the stack segments, so
// large does not find enough space for its frame on this stack.
static char altstack[1000000];

int
main (void)
{
  stack_t s;
  struct sigaction a;

  memset (&s, 0, sizeof s);
  s.ss_sp = altstack;
  s.ss_size = sizeof altstack;
  if (sigaltstack (&s, NULL) != 0)
    abort ();

  memset (&a, 0, sizeof a);
  a.sa_handler = handler;
  a.sa_flags = SA_ONSTACK;
  if (sigaction (SIGUSR1, &a, NULL) != 0)
    abort ();

  interrupted ();
  return 0;
}
