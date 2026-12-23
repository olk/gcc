/* { dg-do compile } */
/* { dg-additional-options "-O2 -mno-speculate-indirect-jumps" } */
/* { dg-warning "'-mno-speculate-indirect-jumps' is deprecated" "" { target *-*-* } 0 } */
/* { dg-require-effective-target fiber_switch } */

/* A switch prevents speculation in the same way as other indirect jumps.  */

void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler {crset 2\n\tbeqctr-} } } */
/* { dg-final { scan-assembler-not {\tbctr\n} } } */
