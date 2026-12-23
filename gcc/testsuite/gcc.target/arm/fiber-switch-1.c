/* { dg-do compile } */
/* { dg-require-effective-target arm_thumb2_ok } */
/* { dg-options "-O2 -mthumb" } */
/* { dg-skip-if "" { *-*-* } { "-marm" } { "" } } */
/* { dg-require-effective-target fiber_switch } */

/* The address at which a fiber continues is a multiple of 4, because ADR cannot
   compute others in Thumb code.  */

void *
f (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/* { dg-final { scan-assembler {\tadr\tr3, (\.L[0-9]+)\n.*\tbx\tip\n\t\.align\t2\n\1:\n} } } */
