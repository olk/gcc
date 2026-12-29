/* The static chain must not overwrite an anonymous argument in r3.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_arm_ok } */
/* { dg-options "-O2 -marm -mapcs-frame -fno-omit-frame-pointer" } */

#include <stdarg.h>
#include <stdlib.h>

static int __attribute__ ((noipa))
outer (int x)
{
  int __attribute__ ((noipa))
  inner (int n, ...)
  {
    va_list ap;
    int res = x;

    va_start (ap, n);
    for (int i = 0; i < n; ++i)
      res = res * 10 + va_arg (ap, int);
    va_end (ap);
    return res;
  }

  return inner (5, 1, 2, 3, 4, 5);
}

int
main (void)
{
  if (outer (0) != 12345)
    abort ();
  return 0;
}
