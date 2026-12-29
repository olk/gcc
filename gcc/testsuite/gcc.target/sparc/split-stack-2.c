/* The check of a small frame compares the stack pointer directly.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -fno-pic -fomit-frame-pointer" } */

void use (void *);

int
small (int i)
{
  char buf[16];

  use (buf);
  return i;
}

int
large (int i)
{
  char buf[100000];

  use (buf);
  return i;
}

/* The arguments on the stack are copied, too.  */

int
arguments (long a, long b, long c, long d, long e, long f, long g, int i)
{
  char buf[16];

  use (buf);
  return i;
}

/* A function without a frame needs no check.  With -fPIC or
   -fno-omit-frame-pointer it has a frame.  */

int
leaf (int i)
{
  return i + 1;
}

/* { dg-final { scan-assembler-times {\tldx\t\[%g7\+56\], %g1\n} 3 } } */
/* { dg-final { scan-assembler-times {\tcmp\t%sp, %g1\n\tblu,pn\t%xcc, [^\n]*\n\t nop\n} 2 } } */
/* { dg-final { scan-assembler-times {\tcmp\t%g4, %g1\n\tblu,pn\t%xcc, [^\n]*\n\t nop\n} 1 } } */
/* { dg-final { scan-assembler-times {\tstx\t%o7, \[%sp\+2183\]\n} 3 } } */
/* { dg-final { scan-assembler-times {\tcall\t__morestack, 0\n\t mov\t48, %g1\n} 2 } } */
/* { dg-final { scan-assembler-times {\tcall\t__morestack, 0\n\t mov\t64, %g1\n} 1 } } */
