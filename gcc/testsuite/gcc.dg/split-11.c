/* The stack check at the start of a function must include the arguments
   that the function passes on the stack.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <stdlib.h>

struct args
{
  char buf[50000];
};

static struct args a;

/* Use a noinline function to ensure that the buffer is not removed
   from the stack.  */
static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

static int __attribute__ ((noipa))
f (struct args b)
{
  return b.buf[0] + b.buf[sizeof b.buf - 1];
}

/* This function has a small frame.  */

static int __attribute__ ((noipa))
g (void)
{
  return f (a) + 1;
}

/* The buffer does not fit on the initial stack, so this function runs in a
   new stack segment, which is not much larger than its frame.  */

static int __attribute__ ((noipa))
h (void)
{
  char buf[20000];
  int ret;

  use_buffer (buf);
  ret = g ();
  use_buffer (buf);
  return ret;
}

int
main (void)
{
  a.buf[0] = 1;
  a.buf[sizeof a.buf - 1] = 2;
  if (h () != 4)
    abort ();
  return 0;
}
