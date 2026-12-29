/* The check of a small frame compares the stack pointer directly.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -mcmodel=normal -fomit-frame-pointer -fsplit-stack" } */
/* { dg-additional-options "-ffat-lto-objects" } */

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

/* A naked function takes care of the stack itself.  */

int __attribute__ ((naked))
naked (int i)
{
  asm ("jr\t$ra");
}

/* { dg-final { scan-assembler-times {\tld\.d\t\$r12,\$r2,-8\n\tbltu\t\$r3,\$r12,} 1 } } */
/* { dg-final { scan-assembler-times {\tbltu\t\$r16,\$r12,} 1 } } */
/* { dg-final { scan-assembler-times {\tpcaddi\t\$r18,2\n\tb\t__morestack\n} 2 } } */
/* { dg-final { scan-assembler-times {__morestack} 2 } } */
