/* { dg-do compile } */
/* { dg-options "-O2 -mavx2 -fcf-protection=none" } */
/* { dg-require-effective-target fiber_switch } */

/* The upper halves of the registers are cleared for the other fiber only if
   they may be in use.  */

typedef double v4df __attribute__ ((vector_size (32)));

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler-not "vzeroupper" } } */
