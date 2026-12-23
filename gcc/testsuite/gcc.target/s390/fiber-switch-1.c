/* { dg-do compile } */
/* { dg-options "-O2 -mindirect-branch-jump=thunk" } */
/* { dg-require-effective-target fiber_switch } */

/* A switch uses the same thunks as other indirect jumps.  */

void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

void
g (void *to, void *value)
{
  __builtin_fiber_jump (to, value);
}

/* { dg-final { scan-assembler-times {\tjg\t__s390_indirect_jump_r5} 2 } } */
