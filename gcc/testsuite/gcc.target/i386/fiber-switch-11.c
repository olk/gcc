/* { dg-do run } */
/* { dg-options "-O2 -mindirect-branch=thunk -fcf-protection=none -mtune=generic" } */
/* { dg-require-effective-target fiber_switch } */
/* { dg-skip-if "the options cannot be combined" { *-*-* } { "-mcmodel=large" } { "" } } */

/* The prologue saves many registers, which it could do in the red zone, but the
   thunk writes below the stack pointer.  */

#include "../../gcc.dg/fiber-switch-3.c"
