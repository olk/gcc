/* Like split-stack-7.c, but unwind through __morestack.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-skip-if "the files need different GOTs" { *-*-* } { "-flto*" } { "" } } */
/* { dg-options "-fsplit-stack -mlarge-data -fexceptions" } */
/* { dg-additional-sources "split-stack-got.c" } */

#include "../../gcc.dg/split-28.c"
