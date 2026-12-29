/* va_arg can read arguments that the prologue has just stored relative to the
   frame pointer.  The compiler must not reorder these accesses.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fno-omit-frame-pointer -fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

/* Change the stack below the caller.  */

static void __attribute__ ((noipa))
clear_stack (void)
{
  long buf[100];

  __builtin_memset (buf, 0x55, sizeof (buf));
  __asm__ volatile ("" : : "r" (buf) : "memory");
}

static long __attribute__ ((noipa))
one (long n, ...)
{
  va_list ap;
  long res;

  va_start (ap, n);
  res = va_arg (ap, long);
  va_end (ap);
  return res + n;
}

static long __attribute__ ((noipa))
three (long n, ...)
{
  va_list ap;
  long res;

  va_start (ap, n);
  res = va_arg (ap, long);
  res = res * 10 + va_arg (ap, long);
  res = res * 10 + va_arg (ap, long);
  va_end (ap);
  return res + n;
}

static double __attribute__ ((noipa))
floating (int n, ...)
{
  va_list ap;
  double res;

  va_start (ap, n);
  res = va_arg (ap, double);
  res = res * 10 + va_arg (ap, double);
  va_end (ap);
  return res + n;
}

static long __attribute__ ((noipa))
with_buffer (long n, ...)
{
  char buf[64];
  va_list ap;
  long res;

  __asm__ volatile ("" : : "r" (buf) : "memory");
  va_start (ap, n);
  res = va_arg (ap, long);
  va_end (ap);
  return res + n;
}

int
main (void)
{
  clear_stack ();
  if (one (1000, 1) != 1001)
    abort ();
  clear_stack ();
  if (three (1000, 1, 2, 3) != 1123)
    abort ();
  clear_stack ();
  if (floating (100, 1.0, 2.0) != 112.0)
    abort ();
  clear_stack ();
  if (with_buffer (1000, 4) != 1004)
    abort ();
  return 0;
}
