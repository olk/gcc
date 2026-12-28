/* { dg-do compile } */
/* { dg-options "-fsanitize=shadow-call-stack -ffixed-x18 -fno-exceptions" { target { aarch64*-*-* && { ! *-*-darwin* } } } } */
/* { dg-options "-fstack-limit-symbol=limit" { target { { ! aarch64*-*-* } || *-*-darwin* } } } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-skip-if "the errors are reported at link time" { *-*-* } { "-flto*" } { "" } } */

/* The options that assume one stack per thread are rejected.  */

typedef void *state[6];

void
init (void *s, void *top, void (*entry) (void *, void *))
{
  __builtin_fiber_init (s, top, entry); /* { dg-error "cannot be used with" } */
}

void *
resume (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value); /* { dg-error "cannot be used with" } */
}

void
finish (void *to, void *value)
{
  __builtin_fiber_jump (to, value); /* { dg-error "cannot be used with" } */
}
