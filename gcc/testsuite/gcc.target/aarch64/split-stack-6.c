/* __morestack cannot run in streaming mode.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -march=armv9-a+sme -fsplit-stack -fno-lto" } */

void use (void *) __arm_streaming_compatible;

/* This function enters streaming mode itself.  */

__arm_locally_streaming void
f (void)
{
  char buf[100];

  use (buf);
}

void
g (void) __arm_streaming_compatible
{
  char buf[100];

  use (buf);
} /* { dg-message "sorry, unimplemented: '-fsplit-stack' for functions with a streaming interface or shared SME state" } */
