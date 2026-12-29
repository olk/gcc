/* A function without a register window of its own would change %fp of
   __morestack, which is %sp of the previous register window.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-mflat -fsplit-stack" } */
/* { dg-error "'-fsplit-stack' currently only supported" "" { target *-*-* } 0 } */
/* { dg-error "'-fsplit-stack' is not supported" "" { target *-*-* } 0 } */

int i;
