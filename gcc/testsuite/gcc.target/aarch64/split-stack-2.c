/* The check of a small frame compares the stack pointer directly.  With
   branch protection, __morestack needs a landing pad to continue the
   function.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -mbranch-protection=standard" } */
/* { dg-additional-options "-fno-rename-registers -mno-track-speculation" } */

void use (void *);

int
small (int i)
{
  char buf[100];

  use (buf);
  return i;
}

int
large (int i)
{
  char buf[4000];

  use (buf);
  return i;
}

/* A function without a frame needs no check.  */

int
leaf (int i)
{
  return i + 1;
}

/* { dg-final { scan-assembler-times {mrs\tx16, tpidr_el0\n\tldr\tx16, \[x16, 8\]\n\tcmp\tsp, x16\n} 1 } } */
/* { dg-final { scan-assembler-times {\tcmp\tx10, x16\n} 1 } } */
/* { dg-final { scan-assembler-times {\tadr\tx12, \.\+8\n\tb\t__morestack\n\thint\t34 } 2 } } */
