/* With o32 and -mframe-header-opt, a caller does not always provide the area in
   which a function may store its register arguments.  __morestack must not use
   it then.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-mno-shared -mplt -mframe-header-opt" } */
/* { dg-additional-options "-fsplit-stack" } */

#include <stdlib.h>

/* A local function without calls and asm statements, whose arguments stay in
   registers.  */

static int NOCOMPRESSION __attribute__ ((noinline, noclone))
callee (int a, int b, int c, int d)
{
  volatile char buf[1000000];

  buf[a] = b;
  return buf[a] + c + d;
}

/* The frame of this function starts with the registers that it saves.  */

static int NOCOMPRESSION __attribute__ ((noinline, noclone))
caller (int x)
{
  return callee (1, 2, 3, 4) + x;
}

int NOCOMPRESSION
main (void)
{
  register int saved asm ("$16") = 5;

  asm ("" : "+r" (saved));
  for (int i = 0; i < 2; ++i)
    if (caller (i) != 9 + i)
      abort ();
  asm ("" : "+r" (saved));
  if (saved != 5)
    abort ();
  return 0;
}
