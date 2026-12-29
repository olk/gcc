/* The first call of the profiler can go through the dynamic loader, which
   changes more registers.  A variadic function must still find its
   arguments.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-profiling "-pg" } */
/* { dg-options "-pg -fno-shrink-wrap -fsplit-stack" } */
/* { dg-additional-options "-mno-fentry" { target i?86-*-* x86_64-*-* } } */

#include <stdarg.h>
#include <stdlib.h>

static void __attribute__ ((noipa, no_instrument_function))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

static double __attribute__ ((noipa))
sum (int n, ...)
{
  char buf[300];
  va_list ap;
  double res = 0;

  use_buffer (buf);
  va_start (ap, n);
  for (int i = 0; i < n; ++i)
    {
      res += va_arg (ap, long);
      res += va_arg (ap, double);
    }
  va_end (ap);
  return res;
}

int __attribute__ ((no_instrument_function))
main (void)
{
  if (sum (9, 1L, 0.5, 2L, 0.5, 3L, 0.5, 4L, 0.5, 5L, 0.5, 6L, 0.5, 7L, 0.5,
	   8L, 0.5, 9L, 0.5) != 49.5)
    abort ();
  return 0;
}
