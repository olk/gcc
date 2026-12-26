/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -mapxf -mapx-inline-asm-use-gpr32 -fcf-protection=none -fomit-frame-pointer" } */
/* { dg-require-effective-target fiber_switch } */

/* The switch does not preserve the additional registers of APX either.  */

void *
foo (void *from, void *to, void *value, long *p)
{
  register long x __asm__ ("r20") = *p;
  __asm__ ("" : "+r" (x));
  long live = x;
  value = __builtin_fiber_switch (from, to, value);
  *p = live;
  return value;
}

/* The value is on the stack while the fiber is suspended.  */
/* { dg-final { scan-assembler {movq[ \t]+%r20, [0-9]*\(%rsp\)} } } */
/* { dg-final { scan-assembler {movq[ \t]+[0-9]*\(%rsp\), %r} } } */
