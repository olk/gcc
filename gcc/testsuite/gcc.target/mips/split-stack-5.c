/* The first call of _mcount can go through the dynamic loader.  A variadic
   nested function needs both its static chain and the pointer to its variadic
   arguments after that call.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-profiling "-pg" } */
/* { dg-options "-pg" } */
/* { dg-additional-options "-fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

#ifndef SIZE
# define SIZE 300000
#endif

static void NOCOMPRESSION __attribute__ ((noipa, no_instrument_function))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

int NOCOMPRESSION __attribute__ ((no_instrument_function))
main (void)
{
  volatile int x = 1000;
  long NOCOMPRESSION __attribute__ ((noipa))
  sum (int n, ...)
  {
    char buf[SIZE];
    long res = x;
    va_list ap;

    use_buffer (buf);
    va_start (ap, n);
    while (n-- > 0)
      res += va_arg (ap, long);
    va_end (ap);
    return res + x;
  }

  for (int i = 0; i < 2; ++i)
    if (sum (10, 1L, 2L, 3L, 4L, 5L, 6L, 7L, 8L, 9L, 10L) != 2055)
      abort ();
  return 0;
}
