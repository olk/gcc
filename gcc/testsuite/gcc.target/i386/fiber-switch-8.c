/* { dg-do compile } */
/* { dg-options "-O2 -masm=intel -fcf-protection=branch -mindirect-branch=keep" } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-require-effective-target cet } */
/* { dg-require-effective-target masm_intel } */

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

void
bar (void *to, void *value)
{
  __builtin_fiber_jump (to, value);
}

/* { dg-final { scan-assembler-times "jmp\[ \t\]+\[re\]ax" 2 } } */
/* { dg-final { scan-assembler-not "%" } } */
