/* __morestack does not preserve the SVE registers for arguments.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -march=armv8.2-a+sve -fsplit-stack -fno-lto" } */

#include <arm_sve.h>

void use (void *);

svint32_t
f (svint32_t x)
{
  char buf[100];

  use (buf);
  return x;
} /* { dg-message "sorry, unimplemented: '-fsplit-stack' for functions with SVE arguments or results" } */
