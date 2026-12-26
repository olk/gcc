/* { dg-do compile } */
/* { dg-options "-O2 -mindirect-branch=thunk-extern -fcf-protection=none" } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-skip-if "the options cannot be combined" { *-*-* } { "-mcmodel=large" } { "" } } */

/* The jump uses the thunk.  The function that jumps must not use the red zone,
   although it is a leaf function.  */

void *
foo (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

void
bar (void *to, int i)
{
  volatile int a[4];
  a[i] = 1;
  __builtin_fiber_jump (to, (void *) (__UINTPTR_TYPE__) a[i]);
}

/* { dg-final { scan-assembler-times "jmp\[ \t\]+_?__x86_indirect_thunk_\[re\]ax" 2 } } */
/* { dg-final { scan-assembler-not "jmp\[ \t\]+\\*" } } */
