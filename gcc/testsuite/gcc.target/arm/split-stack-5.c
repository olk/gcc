/* va_start needs the register of the static chain.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -ffat-lto-objects" } */

#include <stdarg.h>

int
f (int x)
{
  /* This function does not use va_start.  */
  int
  g (int n, ...)
  {
    return x + n;
  }

  int
  h (int n, ...)
  {
    va_list ap;

    va_start (ap, n); /* { dg-message "sorry, unimplemented: '-fsplit-stack' for nested functions that use 'va_start'" } */
    n = va_arg (ap, int);
    va_end (ap);
    return x + n;
  }

  return g (1, 2) + h (1, 2);
}
