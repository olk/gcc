/* Only the link step gets the option -fsplit-stack.  The resolvers of ifunc
   symbols must still not check the stack, see split-36.c.  */
/* { dg-lto-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target static } */
/* { dg-require-ifunc "" } */
/* { dg-lto-options { { -O0 -flto -fno-stack-protector } { -O2 -flto -fno-stack-protector } { -O2 -flto -flto-partition=none -fno-stack-protector } } } */
/* { dg-extra-ld-options "-fsplit-stack -static" } */

#include "../split-36.c"
