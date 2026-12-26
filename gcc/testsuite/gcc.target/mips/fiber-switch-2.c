/* { dg-do compile } */
/* { dg-options "-mabi=32 -mmicromips" } */
/* { dg-skip-if "the error is reported at link time" { *-*-* } { "-flto*" } { "" } } */

/* Like fiber-switch-1.c, but for microMIPS.  */

#ifdef __GCC_HAVE_FIBER_SWITCH
# error "__GCC_HAVE_FIBER_SWITCH is defined"
#endif

NOMICROMIPS void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

MICROMIPS void *
g (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value); /* { dg-error "not supported on this target" } */
}
