/* Like small-data-gp-1.c, but optimized.  */
/* { dg-do compile } */
/* { dg-options "-O2 -msmall-data -mexplicit-relocs" } */

#include "small-data-gp-1.c"

/* { dg-final { scan-assembler-times {\t\.prologue 1\n} 6 } } */
