/* { dg-do compile } */
/* { dg-options "-mabi=32 -mips16 -mno-xgot" } */
/* { dg-skip-if "the error is reported at link time" { *-*-* } { "-flto*" } { "" } } */

/* MIPS16 code cannot switch between fibers.  Other functions of the same file
   can, but the macro only tells about functions without attributes.  */

#ifdef __GCC_HAVE_FIBER_SWITCH
# error "__GCC_HAVE_FIBER_SWITCH is defined"
#endif

NOMIPS16 void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

MIPS16 void *
g (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value); /* { dg-error "not supported on this target" } */
}
