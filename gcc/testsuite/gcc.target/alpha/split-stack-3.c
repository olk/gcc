/* A direct call enters a function behind the insns that load the GP, and
   expects that the GP does not change.  This must also work if the function
   runs on a new stack segment.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack -msmall-text -mexplicit-relocs -save-temps" } */

#include <stdlib.h>

#define SIZE 2000000

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* Return how far the stack pointer has moved.  */

static long __attribute__ ((noipa))
callee (char *caller)
{
  char buf[SIZE];

  use_buffer (buf);
  return caller - buf;
}

static void * __attribute__ ((noipa))
gp (void)
{
  register void *reg __asm__ ("$29");

  __asm__ ("" : "=r" (reg));
  return reg;
}

int
main (void)
{
  char c;
  void *old_gp = gp ();
  long distance = callee (&c);

  /* Without a new segment, the frames are next to each other.  */
  if ((distance > 0 && distance < SIZE + 10000) || gp () != old_gp)
    abort ();
  return 0;
}

/* { dg-final { scan-assembler {\n\tbsr \$26,callee\t\t!samegp\n} } } */
