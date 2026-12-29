/* If __morestack_non_split finds enough stack, it returns to the function
   without allocating a new segment.  It must not do this in a variadic
   function, which expects the frame pointer of __morestack.  Test that it
   recognizes such a function if an ENDBR instruction follows the call.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target cet } */
/* { dg-options "-O2 -fsplit-stack -fcf-protection=branch -Wl,--wrap=__morestack" } */
/* { dg-skip-if "rejects functions with ENDBR" { *-*-* } { "-fuse-ld=gold" } { "" } } */

#include <stdarg.h>
#include <stdlib.h>

/* The limit of the stack in the thread control block.  */
#ifndef __x86_64__
# define SET_GUARD(VALUE) "movl $" #VALUE ", %gs:0x30\n"
#elif defined __LP64__
# define SET_GUARD(VALUE) "movq $" #VALUE ", %fs:0x70\n"
#else
# define SET_GUARD(VALUE) "movl $" #VALUE ", %fs:0x40\n"
#endif

/* The linker calls __morestack_non_split instead of __morestack if a
   function calls code without split stacks.  Do the same here, so that the
   test does not depend on the linker.  With the limit 0 there is always
   enough stack.  */
asm (".pushsection .text\n"
     ".globl __wrap___morestack\n"
     "__wrap___morestack:\n"
     "	" SET_GUARD (0)
     "	jmp __morestack_non_split\n"
     ".popsection\n");

static int __attribute__ ((noipa))
sum (int n, ...)
{
  va_list ap;
  int i, res = 0;

  va_start (ap, n);
  for (i = 0; i < n; ++i)
    res += va_arg (ap, int);
  va_end (ap);
  return res;
}

int
main (void)
{
  /* Let the stack check of the next function fail.  */
  asm (SET_GUARD (-1));
  if (sum (10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10) != 55)
    abort ();
  return 0;
}
