/* The check of a small frame compares the stack pointer directly.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fomit-frame-pointer -fsplit-stack -fno-rename-registers" } */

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

/* An interrupt handler can run on any stack, and a naked function has no
   prologue.  */

void __attribute__ ((interrupt))
handler (void)
{
  char buf[4000];

  use (buf);
}

void __attribute__ ((naked))
naked (void)
{
  __asm__ ("ret");
}

/* { dg-final { scan-assembler-times {\tl[dw]\tt1,-[48]\(tp\)\n\tb(?:ltu|geu)\tsp,t1,} 1 } } */
/* { dg-final { scan-assembler-times {\tb(?:ltu|geu)\tt5,t1,} 1 } } */
/* { dg-final { scan-assembler-times {\tcall\tt0,__morestack\n} 2 } } */
/* { dg-final { scan-assembler-times {\.note\.GNU-split-stack} 1 } } */
