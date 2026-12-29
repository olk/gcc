/* __morestack does not preserve the vector registers for arguments.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-skip-if "" { *-*-* } { "-flto*" } } */
/* { dg-options "-O2 -fomit-frame-pointer -fsplit-stack" } */
/* { dg-add-options riscv_v } */

#include <riscv_vector.h>

void use (void *);

/* A function without a frame needs no check.  */

vint32m1_t
f (vint32m1_t x)
{
  return x;
}

vint32m1_t
g (vint32m1_t x)
{
  char buf[100];

  use (buf);
  return x;
} /* { dg-message "sorry, unimplemented: '-fsplit-stack' for functions with a vector calling convention" } */
