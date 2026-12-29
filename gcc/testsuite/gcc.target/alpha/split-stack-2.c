/* The stack check comes behind the place where direct calls enter the function,
   and it needs the GP.  The check of a small frame compares the stack pointer
   directly.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fomit-frame-pointer -fsplit-stack -mexplicit-relocs" } */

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

/* Only the part of the argument that the caller stored is copied.  */

struct s { long a[9]; };

long
partial (struct s x)
{
  use (&x);
  return x.a[8];
}

/* A function without a frame needs no check.  */

int
leaf (int i)
{
  return i + 1;
}

/* { dg-final { scan-assembler-times {\n\tlda \$29,0\(\$29\)\t\t!gpdisp![0-9]+\n\$(?:small|large|partial)\.\.ng:\n} 3 } } */
/* { dg-final { scan-assembler-times {\n\tcall_pal 0x9e\n} 3 } } */
/* { dg-final { scan-assembler-times {\n\tcmpule \$[0-9]+,\$30,\$[0-9]+\n} 2 } } */
/* { dg-final { scan-assembler-times {\n\tcmpule \$[0-9]+,\$22,\$[0-9]+\n} 1 } } */
/* { dg-final { scan-assembler-times {\n\tjmp \$24,\(\$27\),__morestack\t\t!lituse_jsr![0-9]+\n} 3 } } */
/* { dg-final { scan-assembler-times {\n\tlda \$23,24\(\$31\)\n} 1 } } */
/* { dg-final { scan-assembler {\n\$leaf\.\.ng:\nleaf:\n} } } */
