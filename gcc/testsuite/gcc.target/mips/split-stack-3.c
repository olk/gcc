/* MIPS16 code cannot check the stack.  A function without a frame does not need
   to.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-mabi=32 (-mips16) -mno-xgot" } */
/* { dg-additional-options "-fsplit-stack -fomit-frame-pointer" } */
/* { dg-additional-options "-fno-stack-clash-protection -ffat-lto-objects" } */

void use (void *);

MIPS16 int __attribute__ ((optimize ("O2")))
no_frame (int i)
{
  return i + 1;
}

MIPS16 int
frame (int i)
{
  char buf[100];

  use (buf);
  return i;
} /* { dg-message "sorry, unimplemented: '-fsplit-stack' for MIPS16 and microMIPS functions" } */
