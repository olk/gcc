/* The profiler must be called each time, and not only if the function needs a new
   stack segment.  The code that calls __morestack is at the end of the
   function.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-profiling "-pg" } */
/* { dg-options "-O2 -pg -mno-fentry -fno-shrink-wrap -fsplit-stack" } */
/* { dg-additional-options "-ffat-lto-objects" } */

void use (char *);

void
f (void)
{
  char buf[300];

  use (buf);
}

/* { dg-final { scan-assembler {mcount.*__morestack} } } */
/* { dg-final { scan-assembler-not {__morestack.*mcount} } } */
