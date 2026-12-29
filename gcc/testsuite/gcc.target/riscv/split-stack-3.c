/* A named argument of a variadic function can be partly in the last argument
   register and partly on the stack.  The variadic arguments follow it.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

struct two { long a, b; };

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

#define SUM(NAME, SIZE)							\
static long __attribute__ ((noipa))					\
NAME (long a0, long a1, long a2, long a3, long a4, long a5, int n,	\
      struct two s, ...)						\
{									\
  char buf[SIZE];							\
  va_list ap;								\
  long res = s.a + 2 * s.b;						\
									\
  use_buffer (buf);							\
  va_start (ap, s);							\
  for (int i = 0; i < n; ++i)						\
    {									\
      struct two t = va_arg (ap, struct two);				\
									\
      res += (i + 3) * t.a - t.b;					\
      res += va_arg (ap, int);						\
    }									\
  va_end (ap);								\
  return res + a0 + a1 + a2 + a3 + a4 + a5;				\
}

SUM (small, 100)

/* The buffer needs a new stack segment.  */

SUM (large, 2000000)

/* The variadic argument is in two places, too.  */

static long __attribute__ ((noipa))
split (int n, ...)
{
  char buf[2000000];
  va_list ap;
  long res = 0;

  use_buffer (buf);
  va_start (ap, n);
  for (int i = 0; i < n; ++i)
    res += (i + 1) * va_arg (ap, long);
  struct two t = va_arg (ap, struct two);
  va_end (ap);
  return res + 100 * t.a + 1000 * t.b;
}

int
main (void)
{
  struct two s = { 1000, 2000 }, t = { 30, 7 }, u = { 40, 8 };
  long expected = 1000 + 4000 + 3 * 30 - 7 + 9 + 4 * 40 - 8 + 10 + 21;

  for (int i = 0; i < 2; ++i)
    if (small (1, 2, 3, 4, 5, 6, 2, s, t, 9, u, 10) != expected
	|| large (1, 2, 3, 4, 5, 6, 2, s, t, 9, u, 10) != expected
	|| split (6, 1L, 2L, 3L, 4L, 5L, 6L, s) != 91 + 100000 + 2000000)
      abort ();
  return 0;
}
