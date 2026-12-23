/* { dg-do compile { target rv64 } } */
/* { dg-options "-O2 -march=rv64gc_zicfilp -mabi=lp64d -fcf-protection=branch" } */

/* A switch jumps through t2, so that the address at which a fiber continues
   needs no landing pad.  */

void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler-times {\tjr\tt2\n} 1 } } */
/* { dg-final { scan-assembler-times {\tlpad\t} 1 } } */
