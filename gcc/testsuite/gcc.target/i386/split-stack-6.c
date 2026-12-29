/* In the large code model, the function computes the address of the GOT before
   it reads the register with the address of its variadic arguments.  */
/* { dg-do run { target lp64 } } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -mcmodel=large -fPIC -fsplit-stack" } */
/* { dg-additional-options "-mindirect-branch=keep" } */

#include "../../gcc.dg/split-32.c"
