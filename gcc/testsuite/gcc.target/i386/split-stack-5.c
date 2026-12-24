/* If __morestack_non_split finds enough stack, it skips the RET instruction
   that follows the call and continues in the function.  Test that this works
   with a shadow stack, which does not let a function change its return
   address.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target cet } */
/* { dg-options "-O2 -fsplit-stack -fcf-protection -Wl,--wrap=__morestack" } */
/* { dg-skip-if "rejects functions with ENDBR" { *-*-* } { "-fuse-ld=gold" } { "" } } */
/* { dg-set-target-env-var GLIBC_TUNABLES "glibc.cpu.hwcaps=SHSTK" } */

#include <stdlib.h>

/* The limit of the stack in the thread control block.  */
#ifndef __x86_64__
# define SET_GUARD(VALUE) "movl $" #VALUE ", %gs:0x30\n"
#elif defined __LP64__
# define SET_GUARD(VALUE) "movq $" #VALUE ", %fs:0x70\n"
#else
# define SET_GUARD(VALUE) "movl $" #VALUE ", %fs:0x40\n"
#endif

/* Call __morestack_non_split like the linker does if a function calls code
   without split stacks.  With the limit 0 there is always enough stack.  */
asm (".pushsection .text\n"
     ".globl __wrap___morestack\n"
     "__wrap___morestack:\n"
     "	" SET_GUARD (0)
     "	jmp __morestack_non_split\n"
     ".popsection\n");

/* libgcc uses this variable to keep track of the stack segments.  */
extern __thread void *__morestack_current_segment;

static int __attribute__ ((noipa))
sub (int a, int b, int c, int d, int e, int f, int g, int h)
{
  return a - b - c - d - e - f - g - h;
}

int
main (void)
{
  /* Let the stack check of the next function fail.  */
  asm (SET_GUARD (-1));
  if (sub (100, 1, 2, 3, 4, 5, 6, 7) != 72)
    abort ();
#ifdef __x86_64__
  if (__morestack_current_segment != NULL)
    abort ();
#endif
  return 0;
}
