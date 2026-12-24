/* The same test without the ENDBR instruction.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -fcf-protection=none -Wl,--wrap=__morestack" } */

#include "split-stack-3.c"
