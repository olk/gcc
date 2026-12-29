/* The stack probes before the SAVE instruction must not use a register that
   contains an argument.  */
/* { dg-do run } */
/* { dg-require-effective-target trampolines } */
/* { dg-options "-O2 -fstack-clash-protection -frename-registers -mno-app-regs" } */

#include <stdlib.h>

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* The nested function gets a static chain, so that no global register is
   free.  */

static long __attribute__ ((noipa))
outer (long x)
{
  long y = x + 1;

  long __attribute__ ((noipa))
  inner (long a, long b, long c, long d, long e, long f)
  {
    char buf[100000];

    use_buffer (buf);
    return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + y;
  }

  return inner (1, 2, 3, 4, 5, 6);
}

int
main (void)
{
  if (outer (7) != 99)
    abort ();
  return 0;
}
