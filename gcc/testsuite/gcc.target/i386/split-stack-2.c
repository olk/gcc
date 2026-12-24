/* Like gcc.dg/split-13.c, but preserve_none functions use another register
   to realign the stack.  */
/* { dg-do run { target { ! ia32 } } } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

/* Use a noinline function to ensure that the buffer is not removed
   from the stack.  The last arguments are passed on the stack.  */
static void __attribute__ ((noipa))
use_buffer (char *buf, int a, int b, int c, int d, int e, int f, int g, int h)
{
  buf[0] = a + b + c + d + e + f + g + h;
}

/* The buffer does not fit on the initial stack.  */

static void __attribute__ ((noipa, preserve_none))
f (int n, ...)
{
  char buf[20000] __attribute__ ((aligned (64)));
  va_list ap;
  int i;

  use_buffer (buf, 1, 2, 3, 4, 5, 6, 7, 8);
  va_start (ap, n);
  for (i = 1; i <= n; ++i)
    if (va_arg (ap, int) != i)
      abort ();
  va_end (ap);
}

int
main (void)
{
  f (10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
  return 0;
}
