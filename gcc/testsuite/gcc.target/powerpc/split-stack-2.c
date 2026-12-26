/* Like split-stack-1.c, but always with GNU ld.  GCC links programs with
   split stacks with gold if it is available.  */
/* { dg-do run { target { powerpc64le-*-* && power10_hw } } } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target pthread_h } */
/* { dg-options "-O2 -mcpu=power10 -mcmodel=medium -fsplit-stack -fexceptions -pthread -fuse-ld=bfd" } */
/* { dg-skip-if "incompatible with -mcmodel=medium" { *-*-* } { "-mminimal-toc" } { "" } } */

#include "split-stack-1.c"
