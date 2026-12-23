/* { dg-do compile { target { ! ia32 } } } */
/* { dg-options "-O2 -fcf-protection=none" } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-require-effective-target avx512f } */

/* The switch preserves none of the registers that the function can use.  Here
   the target attribute adds some.  */

typedef double v8df __attribute__ ((vector_size (64)));

__attribute__ ((target ("avx512f"))) void *
foo (void *from, void *to, void *value, v8df *p)
{
  register v8df x __asm__ ("xmm20") = *p;
  __asm__ ("" : "+v" (x));
  v8df live = x;
  value = __builtin_fiber_switch (from, to, value);
  *p = live;
  return value;
}

/* The value is on the stack while the fiber is suspended.  */
/* { dg-final { scan-assembler {vmovapd[ \t]+%zmm20, [0-9]*\(%rsp\)} } } */
/* { dg-final { scan-assembler {vmovapd[ \t]+[0-9]*\(%rsp\), %zmm} } } */
