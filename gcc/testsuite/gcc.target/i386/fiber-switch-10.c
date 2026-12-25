/* { dg-do compile { target { ! lp64 } } } */
/* { dg-options "-O2 -fcf-protection=return -mindirect-branch=keep" } */
/* { dg-require-effective-target fiber_switch } */

/* The system does not offer shadow stacks to these programs.  */

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler-not "ssp" } } */
