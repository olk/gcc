/* The memory fallback for 'g' must not restart LRA for a recognized insn.
   Otherwise a 64-bit multiply on MIPS o32 needs reloads without end.  */
/* { dg-do compile { target mips*-*-* } } */
/* { dg-options "-O2" } */

typedef unsigned long long u64;

u64 __attribute__ ((noipa))
mul (u64 a, u64 b)
{
  return a * b;
}
