/* Like split-15.c, but optimized for size.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target gold_split_stack } */
/* { dg-skip-if "gold rejects long address mode" { *-*-* } { "-maddress-mode=long" } { "" } } */
/* { dg-skip-if "gold rejects the large code model" { powerpc64le-*-* } { "-mcmodel=large" } { "" } } */
/* { dg-options "-Os -fsplit-stack -fuse-ld=gold" } */
/* { dg-additional-options "-fcf-protection=none" { target i?86-*-* x86_64-*-* } } */

#include "split-15.c"
