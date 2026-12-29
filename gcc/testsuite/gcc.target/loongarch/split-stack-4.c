/* The jump to __morestack and the address behind it must be right with every
   code model.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdlib.h>

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* Each function reaches the end of several stack segments.  The last argument
   is on the stack.  */

#define DOWN(MODEL)							\
static int __attribute__ ((noipa, target ("cmodel=" #MODEL)))		\
MODEL (int i, int b, int c, int d, int e, int f, int g, int h, int j)	\
{									\
  char buf[1000];							\
  int res = b + c + d + e + f + g + h + j;				\
									\
  use_buffer (buf);							\
  if (i > 0)								\
    res += MODEL (i - 1, j, b, c, d, e, f, g, h);			\
  use_buffer (buf);							\
  return res;								\
}

DOWN (normal)
DOWN (medium)
DOWN (extreme)

int
main (void)
{
  if (normal (999, 1, 2, 3, 4, 5, 6, 7, 8) != 36000
      || medium (999, 1, 2, 3, 4, 5, 6, 7, 8) != 36000
      || extreme (999, 1, 2, 3, 4, 5, 6, 7, 8) != 36000)
    abort ();
  return 0;
}
