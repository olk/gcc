/* The frame pointer must also be right if the function stores the static chain
   above its frame.  */
/* { dg-do run } */
/* { dg-require-effective-target arm_arm_ok } */
/* { dg-options "-Os -marm -fstack-clash-protection -fno-omit-frame-pointer" } */

#include "nested-apcs.c"
