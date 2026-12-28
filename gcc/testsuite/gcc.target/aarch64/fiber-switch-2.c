/* { dg-do compile { target fiber_switch } } */
/* { dg-options "-O2 -mbranch-protection=standard -mharden-sls=retbr" } */
/* { dg-require-effective-target lp64 } */

/* The address at which a fiber continues is a landing pad, speculation stops
   behind the jump, and the switch changes the guarded control stack.  */

void *
switch_fiber (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler {br\tx16\n\t(dsb\tsy\n\tisb|sb)\n\.?L[0-9]+:\n\thint\t36 // bti j\n} } } */
/* { dg-final { scan-assembler-times {// gcsss1\n} 1 } } */
/* { dg-final { scan-assembler {// gcsss2\n\tstr\tx17, \[x2, 40\]\n} } } */
