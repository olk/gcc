/* Jumps over more than 1 MiB change RA.  The stack check of such a large
   function must not use them, because RA is not saved yet.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdlib.h>

#define REPEAT4(X) X X X X
#define REPEAT16(X) REPEAT4 (REPEAT4 (X))
#define REPEAT256(X) REPEAT16 (REPEAT16 (X))
#define REPEAT65536(X) REPEAT256 (REPEAT256 (X))

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\1';
}

static int __attribute__ ((noipa))
large (int i)
{
  char buf[2000000];

  use_buffer (buf);
  if (i == 12345)
    {
      __asm__ volatile (REPEAT65536 ("fence\n"));
      use_buffer (buf);
      __asm__ volatile (REPEAT65536 ("fence\n"));
      use_buffer (buf);
      __asm__ volatile (REPEAT65536 ("fence\n"));
      use_buffer (buf);
      __asm__ volatile (REPEAT65536 ("fence\n"));
      use_buffer (buf);
      __asm__ volatile (REPEAT65536 ("fence\n"));
      use_buffer (buf);
    }
  return i + buf[0];
}

int
main (void)
{
  for (int i = 0; i < 3; ++i)
    if (large (i) != i + 1)
      abort ();
  return 0;
}
