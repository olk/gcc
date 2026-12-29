/* { dg-do compile } */
/* { dg-options "-O2 -fcf-protection=branch" } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-require-effective-target cet } */
/* { dg-skip-if "one more after __morestack" { *-*-* } { "-fsplit-stack" } { "" } } */

/* The address at which the fiber continues is the target of an indirect
   jump.  */

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler-times "endbr64" 2 { target { ! ia32 } } } } */
/* { dg-final { scan-assembler-times "endbr32" 2 { target ia32 } } } */
/* { dg-final { scan-assembler-not "notrack" } } */
