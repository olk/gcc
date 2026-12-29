/* The call of the profiler must not be part of the code that gets a new stack
   segment, and must not change the registers that the function needs.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-profiling "-pg" } */
/* { dg-options "-O2 -pg -fno-shrink-wrap -fsplit-stack" } */
/* { dg-additional-options "-Wno-psabi" } */
/* { dg-additional-options "-mno-fentry" { target i?86-*-* x86_64-*-* } } */

#include "split-24.c"
