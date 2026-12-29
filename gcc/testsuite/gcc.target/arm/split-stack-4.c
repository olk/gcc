/* The stack check cannot call a function to get the thread pointer.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -mtp=soft" } */

void
f (void)
{
}

/* { dg-error "'-fsplit-stack' needs 32-bit instructions and the thread pointer in a register" "" { target *-*-* } 0 } */
