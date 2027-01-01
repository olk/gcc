// The resolver that the compiler writes for a function with several versions
// must not check the stack, see gcc.dg/split-36.c.
// { dg-do compile }
// { dg-require-effective-target split_stack }
// { dg-require-ifunc "" }
// { dg-options "-O2 -fsplit-stack" }

int f () __attribute__ ((target ("default")));
int f () __attribute__ ((target ("avx2")));

int (*pointer) () = f;

// { dg-final { scan-assembler "_Z1fv.resolver:" } }
// { dg-final { scan-assembler-not "__morestack" } }
