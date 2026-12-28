/* A variadic function that does not check the stack must find its arguments,
   although the file is compiled with split stacks.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

/* The last arguments are passed on the stack.  */

static int __attribute__ ((noipa, no_split_stack))
sum (int n, ...)
{
  va_list ap;
  int i, res = 0;

  va_start (ap, n);
  for (i = 0; i < n; ++i)
    res += va_arg (ap, int);
  va_end (ap);
  return res;
}

int
main (void)
{
  if (sum (10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10) != 55)
    abort ();
  return 0;
}
