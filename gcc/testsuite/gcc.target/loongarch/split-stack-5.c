/* The same with macros of the assembler for the addresses.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -mexplicit-relocs=none -fsplit-stack -save-temps" } */

#include "split-stack-4.c"

/* { dg-final { scan-assembler-not "call36\\(__morestack\\)" } } */
