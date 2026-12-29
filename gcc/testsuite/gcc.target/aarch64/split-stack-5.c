/* A function with this attribute can get arguments in all registers.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -fno-lto" } */

void use (void *);

int __attribute__ ((preserve_none))
f (int x)
{
  char buf[100];

  use (buf);
  return x;
} /* { dg-message "sorry, unimplemented: '-fsplit-stack' for functions with the 'preserve_none' attribute" } */
