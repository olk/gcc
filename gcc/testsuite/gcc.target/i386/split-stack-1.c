/* The stack check must include the space that is lost when a function
   realigns the stack.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <stdlib.h>

/* See libgcc/generic-morestack.c.  */
extern void __splitstack_getcontext (void *context[10]);

#define STACK_GUARD 3

/* Use a noinline function to ensure that the buffer is not removed
   from the stack.  The last arguments are passed on the stack.  */
static void __attribute__ ((noipa))
use_buffer (char *buf, int a, int b, int c, int d, int e, int f, int g, int h)
{
  buf[0] = a + b + c + d + e + f + g + h;
}

/* The buffer is on the stack, so it must be above the guard.  */

static void __attribute__ ((noipa))
realign (void)
{
  char buf[64] __attribute__ ((aligned (4096)));
  void *context[10];

  use_buffer (buf, 1, 2, 3, 4, 5, 6, 7, 8);
  __splitstack_getcontext (context);
  if (buf < (char *) context[STACK_GUARD])
    abort ();
}

/* Call the function at every distance from the end of the stack.  */

static void __attribute__ ((noipa))
down (int i)
{
  realign ();
  if (i > 0)
    down (i - 1);
  __asm__ volatile ("");
}

int
main (void)
{
  down (1000);
  return 0;
}
