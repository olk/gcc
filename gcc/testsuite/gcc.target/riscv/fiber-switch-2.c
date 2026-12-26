/* { dg-do compile { target rv64 } } */
/* { dg-options "-O2 -march=rv64gc_zicfiss -mabi=lp64d -fcf-protection=return" } */
/* { dg-skip-if "the error is reported at link time" { *-*-* } { "-flto*" } { "" } } */

/* Shadow stacks are not switched.  */

void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
} /* { dg-error "cannot be compiled with '-fcf-protection=return'" "" { target *-*-* } 0 } */
