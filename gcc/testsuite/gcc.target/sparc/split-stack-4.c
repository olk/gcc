/* This code model reserves %g4, which the stack check uses.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-mcmodel=embmedany -fsplit-stack -ffat-lto-objects" } */

void
f (void) /* { dg-message "sorry, unimplemented: '-fsplit-stack' with register '%g1' or '%g4' fixed" } */
{
}
