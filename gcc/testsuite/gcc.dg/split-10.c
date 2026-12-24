/* When __morestack uses a stack segment again, the segment must be large
   enough for the frame of the function and for its arguments, which are
   copied to the new stack.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <stdlib.h>
#include <string.h>

struct args
{
  char buf[50000];
};

/* Use a noinline function to ensure that the buffer is not removed
   from the stack.  */
static void __attribute__ ((noipa))
fill_buffer (char *buf, size_t size)
{
  memset (buf, 1, size);
}

/* This leaves a stack segment that is large enough for the frame of f2,
   but not for its argument.  */

static void __attribute__ ((noipa))
f1 (void)
{
  char buf[100000];

  fill_buffer (buf, sizeof buf);
}

static void __attribute__ ((noipa))
f2 (struct args a)
{
  char buf[100000];

  fill_buffer (buf, sizeof buf);
  if (a.buf[0] != 2 || a.buf[sizeof a.buf - 1] != 2)
    abort ();
}

int
main (void)
{
  static struct args a;

  memset (a.buf, 2, sizeof a.buf);
  f1 ();
  f2 (a);
  return 0;
}
