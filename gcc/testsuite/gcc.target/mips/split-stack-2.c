/* The check of a small frame compares the stack pointer directly.  The check of
   a huge frame notices that the subtraction wraps around.  A function without a
   frame and an interrupt handler need no check.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "isa_rev>=2 -mabi=32 -msoft-float" } */
/* { dg-additional-options "-fsplit-stack -fomit-frame-pointer" } */
/* { dg-additional-options "-fno-rename-registers" } */
/* { dg-skip-if "code quality test" { *-*-* } { "-O0" } { "" } } */

void use (void *);

NOCOMPRESSION int
small (int i)
{
  char buf[100];

  use (buf);
  return i;
}

NOCOMPRESSION int
large (int i)
{
  char buf[4000];

  use (buf);
  return i;
}

NOCOMPRESSION int
huge (int i)
{
  char buf[0x70000000];

  use (buf);
  return i;
}

NOCOMPRESSION int
no_frame (int i)
{
  return i + 1;
}

NOCOMPRESSION void __attribute__ ((interrupt))
handler (void)
{
  char buf[4000];

  use (buf);
}

/* { dg-final { scan-assembler-times {\trdhwr\t\$3,\$29\n} 3 } } */
/* { dg-final { scan-assembler-times {\tlw\t\$3,-28676\(\$3\)\n} 3 } } */
/* { dg-final { scan-assembler-times {\tsltu\t\$3,\$sp,\$3\n} 1 } } */
/* { dg-final { scan-assembler-times {\tsltu\t\$3,\$12,\$3\n} 2 } } */
/* { dg-final { scan-assembler-times {\tsltu\t\$13,\$sp,\$12\n} 1 } } */
/* { dg-final { scan-assembler-times {\tor\t\$3,\$3,\$13\n} 1 } } */
/* { dg-final { scan-assembler-times {\tli\t\$13,16\M} 3 } } */
/* { dg-final { scan-assembler-times {\tjalr\t\$14,\$24\n\taddiu\t\$12,\$sp,-[0-9]+\n} 1 } } */
/* { dg-final { scan-assembler-times {\tjalr\t\$14,\$24\n\tnop\n} 2 } } */
