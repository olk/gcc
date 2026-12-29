/* The arguments for __builtin_apply must be on the stack, also close to the end
   of a stack segment.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target untyped_assembly } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdlib.h>

/* A long can use more space on the stack than its size (x32).  */
typedef long long T;

#define PARAMS8(X)							\
  T X##1, T X##2, T X##3, T X##4, T X##5, T X##6, T X##7, T X##8
#define OK8(X, N)							\
  (X##1 == N + 1 && X##2 == N + 2 && X##3 == N + 3 && X##4 == N + 4	\
   && X##5 == N + 5 && X##6 == N + 6 && X##7 == N + 7 && X##8 == N + 8)

/* Use a noinline function to ensure that the buffer is not removed from
   the stack.  */
static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

static void __attribute__ ((noipa))
check (PARAMS8 (a), PARAMS8 (b))
{
  if (!OK8 (a, 0) || !OK8 (b, 8))
    abort ();
}

/* No target passes more than eight of these arguments in registers, so there
   are at least 16 on the stack.  __builtin_apply must not read more: there can
   be nothing behind the arguments at the start of a stack segment.  */

static void __attribute__ ((noipa))
apply (PARAMS8 (a), PARAMS8 (b), PARAMS8 (c))
{
  __builtin_apply ((void (*) (void)) check, __builtin_apply_args (),
		   16 * sizeof (T));
}

/* This reaches the end of several stack segments.  The frames have different
   sizes, to reach different positions there.  */

static void
down (int i)
{
  char buf[16 + i % 16 * 16];

  use_buffer (buf);
  apply (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
	 21, 22, 23, 24);
  if (i > 0)
    down (i - 1);
  use_buffer (buf);
}

int
main (void)
{
  down (2000);
  return 0;
}
