/* __morestack must also work if it does not have the same GOT and GP as the
   function that needs a new stack segment.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-skip-if "the files need different GOTs" { *-*-* } { "-flto*" } { "" } } */
/* { dg-options "-fsplit-stack -mlarge-data -Wno-psabi" } */
/* { dg-additional-sources "split-stack-got.c" } */

#include "../../gcc.dg/split-24.c"
