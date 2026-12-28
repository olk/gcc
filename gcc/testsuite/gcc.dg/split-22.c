/* With some ABIs, a function may store the arguments that it gets in registers
   in the frame of its caller.  This space must also exist if a function runs on
   a new stack segment and ends with a jump to another one.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stddef.h>
#include <stdlib.h>

extern void *__splitstack_find (void *, void *, size_t *, void **, void **,
				void **);

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* Return whether P points to the used part of the stack.  */

static int __attribute__ ((noipa))
on_stack (void *p)
{
  void *segment = NULL, *sp = NULL, *initial_sp = NULL;
  char *stack;
  size_t len;

  while ((stack = __splitstack_find (segment, sp, &len, &segment, &sp,
				     &initial_sp)) != NULL)
    if ((char *) p >= stack && (char *) p < stack + len)
      return 1;
  return 0;
}

static int __attribute__ ((noipa))
callee (long a, long b, long c, long d, long e, long f, long g, long h)
{
  return (on_stack (&a) && on_stack (&b) && on_stack (&c) && on_stack (&d)
	  && on_stack (&e) && on_stack (&f) && on_stack (&g) && on_stack (&h)
	  && a == 8 && b == 7 && c == 6 && d == 5
	  && e == 4 && f == 3 && g == 2 && h == 1);
}

/* Some targets pass more arguments of this type in registers.  */

static int __attribute__ ((noipa))
callee_double (double a, double b, double c, double d, double e, double f,
	       double g, double h, double i, double j, double k, double l,
	       double m)
{
  return (on_stack (&a) && on_stack (&b) && on_stack (&c) && on_stack (&d)
	  && on_stack (&e) && on_stack (&f) && on_stack (&g) && on_stack (&h)
	  && on_stack (&i) && on_stack (&j) && on_stack (&k) && on_stack (&l)
	  && on_stack (&m)
	  && a == 13 && b == 12 && c == 11 && d == 10 && e == 9 && f == 8
	  && g == 7 && h == 6 && i == 5 && j == 4 && k == 3 && l == 2
	  && m == 1);
}

/* The buffer needs a new stack segment, even if gold has made main ask for a
   large one.  It is not in use any more when the function calls the other
   one.  */

static int __attribute__ ((noipa))
caller (long a, long b, long c, long d, long e, long f, long g, long h)
{
  {
    char buf[2000000];

    use_buffer (buf);
  }
  return callee (h, g, f, e, d, c, b, a);
}

static int __attribute__ ((noipa))
caller_double (double a, double b, double c, double d, double e, double f,
	       double g, double h, double i, double j, double k, double l,
	       double m)
{
  {
    char buf[2000000];

    use_buffer (buf);
  }
  return callee_double (m, l, k, j, i, h, g, f, e, d, c, b, a);
}

int
main (void)
{
  if (!caller (1, 2, 3, 4, 5, 6, 7, 8)
      || !caller_double (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13))
    abort ();
  return 0;
}
