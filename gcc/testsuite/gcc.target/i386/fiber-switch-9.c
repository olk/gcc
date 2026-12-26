/* { dg-do compile { target lp64 } } */
/* { dg-options "-O2 -fcf-protection=return -mindirect-branch=keep" } */
/* { dg-require-effective-target fiber_switch } */

/* The shadow stack is changed if there is one.  */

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

/* { dg-final { scan-assembler-times "\trdsspq\t%rax" 2 } } */
/* { dg-final { scan-assembler-times "\trstorssp\t\\(%rax\\)" 2 } } */
/* The switch saves the token for the fiber that is suspended, the jump drops
   it.  */
/* { dg-final { scan-assembler-times "\tsaveprevssp" 1 } } */
/* { dg-final { scan-assembler-times "\tincsspq\t%rax" 1 } } */
