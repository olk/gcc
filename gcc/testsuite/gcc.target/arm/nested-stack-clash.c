/* A nested leaf function that probes the stack has no free register for the
   static chain, and need not have a frame pointer.  */
/* { dg-do run } */
/* { dg-options "-O2 -fstack-clash-protection" } */

#include <stdlib.h>

static int __attribute__ ((noipa))
outer (int x)
{
  int __attribute__ ((noipa))
  inner (int a, int b, int c, int d)
  {
    volatile char buf[20000];

    buf[a] = 1;
    buf[b] = 2;
    return x + a + b + c + d + buf[a] + buf[b];
  }

  return inner (1, 2, 3, 4);
}

int
main (void)
{
  if (outer (100) != 113)
    abort ();
  return 0;
}
