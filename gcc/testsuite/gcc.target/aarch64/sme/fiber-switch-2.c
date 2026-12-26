/* { dg-do compile { target fiber_switch } } */
/* { dg-skip-if "the errors are reported at link time" { *-*-* } { "-flto*" } { "" } } */

#pragma GCC target "+sme"

void *
f1 (void *from, void *to, void *value) __arm_streaming
{
  return __builtin_fiber_switch (from, to, value); /* { dg-message "sorry, unimplemented: '__builtin_fiber_switch' in a streaming function" } */
}

void
f2 (void *to, void *value) __arm_streaming_compatible
{
  __builtin_fiber_jump (to, value); /* { dg-message "sorry, unimplemented: '__builtin_fiber_jump' in a streaming function" } */
}

__arm_new ("za") void
f3 (void *to, void *value)
{
  __builtin_fiber_jump (to, value); /* { dg-message "sorry, unimplemented: '__builtin_fiber_jump' in a function that has SME state" } */
}
