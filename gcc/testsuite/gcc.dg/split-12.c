/* When alloca checks whether there is enough space on the stack, it must
   leave room for the arguments that the function passes on the stack.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <alloca.h>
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

/* The stack has enough space for one of the arrays and for the argument,
   but not for all of them.  */

static int __attribute__ ((noipa))
g (int n)
{
  char *buf = alloca (n);
  int ret;

  use_buffer (buf);
  ret = f (a);
  buf = alloca (n);
  use_buffer (buf);
  return ret + f (a);
}

/* The buffer does not fit on the initial stack, so this function runs in a
   new stack segment, which is not much larger than its frame.  */

static int __attribute__ ((noipa))
h (void)
{
  char buf[20000];
  int ret;

  use_buffer (buf);
  ret = g (40000);
  use_buffer (buf);
  return ret;
}

int
main (void)
{
  a.buf[0] = 1;
  a.buf[sizeof a.buf - 1] = 2;
  if (h () != 6)
    abort ();
  return 0;
}
