/* { dg-do compile { target fpic } } */
/* { dg-options "-O2 -fPIC -fcf-protection=none" } */
/* { dg-require-effective-target fiber_switch } */

/* There is no relocation in the text section.  */

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler "leal\[ \t\]+\\.L\[0-9\]+@GOTOFF\\(%e\[a-z\]+\\), %eax" { target ia32 } } } */
/* { dg-final { scan-assembler "leaq\[ \t\]+\\.?L\[0-9\]+\\(%rip\\), %rax" { target { ! ia32 } } } } */
