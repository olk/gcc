/* A function without a frame ends with the call of another one, and there is no
   stack left when it starts.  It must find its own arguments, although it runs
   on a new stack segment.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */
/* The stubs of gold for calls from PC-relative code overlap.  */
/* { dg-additional-options "-fuse-ld=bfd" { target { powerpc64le-*-* && has_arch_pwr10 } } } */

#include <stdlib.h>

extern void __splitstack_getcontext (void *[10]);
extern void __splitstack_setcontext (void *[10]);

/* The index of the stack guard in the context.  */
#define STACK_GUARD 3

static long __attribute__ ((noipa))
callee (long a, long b)
{
  return 100 * a + b;
}

static long __attribute__ ((noipa))
caller (long a, long b, long c, long d, long e, long f, long g, long h,
	long i, long j, long k, long l)
{
  return callee (k, l);
}

int
main (void)
{
  void *context[10];

  /* The next function that checks the stack gets a new segment.  When it
     returns, the stack guard is right again.  */
  __splitstack_getcontext (context);
  context[STACK_GUARD] = (void *) -1;
  __splitstack_setcontext (context);
  if (caller (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12) != 1112)
    abort ();
  return 0;
}
