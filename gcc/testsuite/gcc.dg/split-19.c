/* With -fstack-clash-protection, the prologue of a function with a large frame
   probes the stack in a loop.  The loop must not use the register that points
   to the arguments.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target supports_stack_clash_protection } */
/* { dg-options "-O2 -fsplit-stack -fstack-clash-protection" } */

#include <stdlib.h>
#include <string.h>

struct args
{
  char buf[200];
};

static void __attribute__ ((noipa))
use (char *buf)
{
  buf[0] = 1;
}

/* This leaves a stack segment with room for two frames of f.  */

static void __attribute__ ((noipa))
big (void)
{
  char buf[300000];

  use (buf);
}

/* Every other call needs a new stack segment.  */

static void __attribute__ ((noipa))
f (int n, struct args a)
{
  char buf[100000];

  use (buf);
  if (n > 0)
    {
      struct args b;

      memset (&b, n - 1, sizeof b);
      f (n - 1, b);
    }
  for (unsigned int i = 0; i < sizeof a.buf; ++i)
    if (a.buf[i] != n)
      abort ();
}

int
main (void)
{
  struct args a;

  big ();
  memset (&a, 10, sizeof a);
  f (10, a);
  return 0;
}
