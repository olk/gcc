/* The stack check would change this variable.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -ffat-lto-objects" } */

register long x __asm__ ("%g4"); /* { dg-warning "call-clobbered register" } */

long
f (void) /* { dg-message "sorry, unimplemented: '-fsplit-stack' with register '%g1' or '%g4' fixed" } */
{
  return x;
}
