/* __morestack stores the arguments of a variadic function as functions with
   FP registers do.  */
/* { dg-do compile } */
/* { dg-options "-fsplit-stack -mno-fp-regs" } */
/* { dg-error "'-fsplit-stack' currently only supported on GNU/Linux with floating-point registers" "" { target *-*-* } 0 } */
/* { dg-error "'-fsplit-stack' is not supported by this compiler configuration" "" { target *-*-* } 0 } */
