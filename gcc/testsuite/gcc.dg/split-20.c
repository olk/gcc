/* A function that runs on a new stack segment ends with the call of another
   one, whose arguments do not fit into registers.  If the call becomes a jump,
   the arguments must be where the other function looks for them.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdlib.h>

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

static long __attribute__ ((noipa))
callee (long a, long b, long c, long d, long e, long f, long g, long h,
	long i, long j, long k, long l)
{
  return (a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h
	  + 9 * i + 10 * j + 11 * k + 12 * l);
}

/* The buffer needs a new stack segment, even if gold has made main ask for a
   large one.  It is not in use any more when the function calls the other
   one.  */

static long __attribute__ ((noipa))
caller (long a, long b, long c, long d, long e, long f, long g, long h,
	long i, long j, long k, long l)
{
  {
    char buf[2000000];

    use_buffer (buf);
  }
  return callee (l, k, j, i, h, g, f, e, d, c, b, a);
}

/* The same with a call through a pointer.  */

static long (*volatile pointer) (long, long, long, long, long, long,
				 long, long, long, long, long, long) = callee;

static long __attribute__ ((noipa))
caller_indirect (long a, long b, long c, long d, long e, long f, long g,
		 long h, long i, long j, long k, long l)
{
  {
    char buf[2000000];

    use_buffer (buf);
  }
  return pointer (l, k, j, i, h, g, f, e, d, c, b, a);
}

int
main (void)
{
  if (caller (12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1) != 650
      || caller_indirect (12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1) != 650)
    abort ();
  return 0;
}
