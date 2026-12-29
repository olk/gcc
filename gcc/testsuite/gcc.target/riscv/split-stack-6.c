/* A function with this attribute has to preserve vector registers, but
   __morestack does not.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-skip-if "" { *-*-* } { "-flto*" } } */
/* { dg-options "-O2 -fsplit-stack" } */
/* { dg-add-options riscv_v } */

void use (void *);

int __attribute__ ((riscv_vector_cc))
f (int x)
{
  char buf[100];

  use (buf);
  return x;
} /* { dg-message "sorry, unimplemented: '-fsplit-stack' for functions with a vector calling convention" } */
