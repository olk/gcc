/* The gold linker changes the stack check of functions that call code without
   split stacks and expects the slow path to call __morestack_non_split.  In
   the large code model, the slow path calls __morestack_large_model, which
   must use the non-split entry point: otherwise gold makes every such
   function switch to a new stack segment, even when there is enough room.  */
/* { dg-do run { target { { x86_64-*-* } && lp64 } } } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target gold_split_stack } */
/* { dg-options "-O2 -fsplit-stack -fuse-ld=gold -mcmodel=large" } */
/* { dg-additional-options "-fcf-protection=none -mindirect-branch=keep" } */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static int __attribute__ ((noipa))
inner (char *outer_local)
{
  char buf[64];
  int res = snprintf (buf, sizeof buf, "%d", 1);
  uintptr_t a = (uintptr_t) outer_local;
  uintptr_t b = (uintptr_t) buf;

  if (res != 1)
    abort ();
  return a > b ? a - b : b - a;
}

static int __attribute__ ((noipa))
outer (void)
{
  char buf[64];
  if (snprintf (buf, sizeof buf, "%d", 0) != 1)
    abort ();
  return inner (buf) < 4096;
}

int
main (void)
{
  if (!outer ())
    abort ();
  return 0;
}
