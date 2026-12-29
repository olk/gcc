/* The check of a small frame compares the stack pointer directly.  The check of
   a large frame must not wrap around.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fomit-frame-pointer -fsplit-stack" } */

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

/* { dg-final { scan-assembler-times {\tmrc\tp15, 0, ip, c13, c0, 3\n\tldr\tip, \[ip, #4\]\n\tcmp\tsp, ip\n} 1 } } */
/* { dg-final { scan-assembler-times {\tmrc\tp15, 0, ip, c13, c0, 3\n\tldr\tip, \[ip, #4\]\n\tsubs\tip, sp, ip\n} 1 } } */
/* { dg-final { scan-assembler-times {\tpush\t{r0, r1, r2, r3}\n\tpush\t{r4, r5, ip, lr}\n\tmov\tr4, #\d+\n\tmov\tr5, #[01]\n\tbl\t__morestack\n} 2 } } */
