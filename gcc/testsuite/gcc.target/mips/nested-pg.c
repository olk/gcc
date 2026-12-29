/* The first call of _mcount can go through the dynamic loader, which does not
   keep the static chain register.  */
/* { dg-do run } */
/* { dg-require-profiling "-pg" } */
/* { dg-options "-pg" } */

#include <stdlib.h>

int NOCOMPRESSION __attribute__ ((no_instrument_function))
main (void)
{
  volatile int x = 42;
  int NOCOMPRESSION __attribute__ ((noipa))
  nested (int y)
  {
    return x + y;
  }

  if (nested (1) != 43)
    abort ();
  return 0;
}
