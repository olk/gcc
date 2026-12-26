/* { dg-do compile } */
/* { dg-options "-O2 -mavx2 -mtune=generic -fcf-protection=none -fno-stack-protector" } */
/* { dg-require-effective-target fiber_switch } */

typedef double v4df __attribute__ ((vector_size (32)));

void *
foo (void *from, void *to, void *value, v4df *p)
{
  *p += *p;
  value = __builtin_fiber_switch (from, to, value);
  *p += *p;
  return value;
}

/* { dg-final { scan-assembler-times "vzeroupper" 2 } } */
