/* { dg-do compile } */
/* { dg-options "-O2 -mno-avx -fcf-protection=none -mindirect-branch=keep -fno-pic -fno-stack-protector" } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-skip-if "calls __morestack" { *-*-* } { "-fsplit-stack" } { "" } } */

/* A switch is one indirect jump.  It neither saves registers that are not live
   nor reads or writes the control registers of the floating-point unit, and it
   does not call a function.  */

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler-times "jmp\[ \t\]+\\*%\[re\]ax" 1 } } */
/* { dg-final { scan-assembler-not "call" } } */
/* { dg-final { scan-assembler-not "stmxcsr|ldmxcsr|fnstcw|fldcw" } } */
/* { dg-final { scan-assembler-not "endbr" } } */
/* { dg-final { scan-assembler-times "mov\[lq\]\[ \t\]+%\[re\]sp, \\(" 1 } } */
/* { dg-final { scan-assembler-times "mov\[lq\]\[ \t\]+\\(%\[re\]\[dc\]\[ix\]\\), %\[re\]sp" 1 } } */
