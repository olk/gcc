/* The epilogue of a function with a large frame needs a temporary register,
   which must not contain an argument of a sibling call.  */
/* { dg-do run } */

#include <stdlib.h>

static void NOCOMPRESSION __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

static long NOCOMPRESSION __attribute__ ((noipa))
callee (long a, long b, long c, long d, long e, long f, long g, long h)
{
  return (a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h);
}

static long NOCOMPRESSION __attribute__ ((noipa))
caller (long a, long b, long c, long d, long e, long f, long g, long h)
{
  {
    char buf[100000];

    use_buffer (buf);
  }
  return callee (h, g, f, e, d, c, b, a);
}

int NOCOMPRESSION
main (void)
{
  if (caller (8, 7, 6, 5, 4, 3, 2, 1) != 204)
    abort ();
  return 0;
}
