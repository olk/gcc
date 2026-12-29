/* Like split-stack-3.c, but the assembler expands the calls.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack -msmall-text -mno-explicit-relocs -save-temps" } */

#include "split-stack-3.c"

/* { dg-final { scan-assembler {\n\tbsr \$26,\$callee\.\.ng\n} } } */
