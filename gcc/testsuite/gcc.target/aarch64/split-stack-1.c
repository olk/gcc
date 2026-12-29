/* Check which registers __morestack preserves, that it copies the arguments on
   the stack, and that it returns to the caller of the function.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdlib.h>
#include <string.h>

struct regs
{
  unsigned long x[31];
  unsigned long sp;
  unsigned __int128 q[32];
};

/* The assembler code uses the variables.  */
#define USED __attribute__ ((used))

/* The registers when the function starts, when it continues on the new segment,
   when it returns, and when its caller continues.  */
struct regs start USED, inner USED, result USED, end USED;
unsigned long args[4] USED = { 0x1111, 0x2222, 0x3333, 0x4444 };
unsigned long inner_args[4] USED;
unsigned long frame_size USED;

#define ADDR(REG, SYM)							\
  "	adrp	" REG ", " SYM "\n"					\
  "	add	" REG ", " REG ", :lo12:" SYM "\n"

/* Save or restore the registers that the test looks at.  x13 contains the
   address, and x16 is a scratch register.  */
#define ALL_X(INSN)							\
  "	" INSN "	x0, x1, [x13]\n"				\
  "	" INSN "	x2, x3, [x13, 16]\n"				\
  "	" INSN "	x4, x5, [x13, 32]\n"				\
  "	" INSN "	x6, x7, [x13, 48]\n"				\
  "	" INSN "	x8, x9, [x13, 64]\n"				\
  "	" INSN "	x14, x15, [x13, 112]\n"				\
  "	" INSN "	x18, x19, [x13, 144]\n"				\
  "	" INSN "	x20, x21, [x13, 160]\n"				\
  "	" INSN "	x22, x23, [x13, 176]\n"				\
  "	" INSN "	x24, x25, [x13, 192]\n"				\
  "	" INSN "	x26, x27, [x13, 208]\n"
#define ALL_Q(INSN)							\
  "	add	x13, x13, 256\n"					\
  "	" INSN "	q0, q1, [x13]\n"				\
  "	" INSN "	q2, q3, [x13, 32]\n"				\
  "	" INSN "	q4, q5, [x13, 64]\n"				\
  "	" INSN "	q6, q7, [x13, 96]\n"				\
  "	" INSN "	q8, q9, [x13, 128]\n"				\
  "	" INSN "	q10, q11, [x13, 160]\n"				\
  "	" INSN "	q12, q13, [x13, 192]\n"				\
  "	" INSN "	q14, q15, [x13, 224]\n"				\
  "	" INSN "	q16, q17, [x13, 256]\n"				\
  "	" INSN "	q18, q19, [x13, 288]\n"				\
  "	" INSN "	q20, q21, [x13, 320]\n"				\
  "	" INSN "	q22, q23, [x13, 352]\n"

void test (void);

asm (
"	.text\n"
"	.type	test, %function\n"
"test:\n"
"	hint	34\n"
"	stp	x29, x30, [sp, -192]!\n"
"	mov	x29, sp\n"
"	stp	x19, x20, [sp, 16]\n"
"	stp	x21, x22, [sp, 32]\n"
"	stp	x23, x24, [sp, 48]\n"
"	stp	x25, x26, [sp, 64]\n"
"	stp	x27, x28, [sp, 80]\n"
"	stp	d8, d9, [sp, 96]\n"
"	stp	d10, d11, [sp, 112]\n"
"	stp	d12, d13, [sp, 128]\n"
"	stp	d14, d15, [sp, 144]\n"
/* The arguments on the stack.  */
"	sub	sp, sp, 32\n"
	ADDR ("x13", "args")
"	ldp	x0, x1, [x13]\n"
"	ldp	x2, x3, [x13, 16]\n"
"	stp	x0, x1, [sp]\n"
"	stp	x2, x3, [sp, 16]\n"
	ADDR ("x13", "start")
"	mov	x0, sp\n"
"	str	x0, [x13, 248]\n"
	ALL_X ("ldp")
	ALL_Q ("ldp")
/* The parameters of __morestack.  */
	ADDR ("x13", "frame_size")
"	ldr	x13, [x13]\n"
"	mov	x10, sp\n"
"	sub	x10, x10, x13\n"
"	mov	x11, 32\n"
"	adr	x12, .Linner\n"
"	adr	x30, .Lend\n"
"	b	__morestack\n"

/* The function continues here.  */
".Linner:\n"
"	hint	34\n"
	ADDR ("x13", "inner")
"	mov	x16, sp\n"
"	str	x16, [x13, 248]\n"
	ALL_X ("stp")
	ALL_Q ("stp")
	ADDR ("x13", "inner_args")
"	ldp	x0, x1, [sp]\n"
"	ldp	x2, x3, [sp, 16]\n"
"	stp	x0, x1, [x13]\n"
"	stp	x2, x3, [x13, 16]\n"
	ADDR ("x13", "result")
	ALL_X ("ldp")
	ALL_Q ("ldp")
"	ret\n"

".Lend:\n"
	ADDR ("x13", "end")
"	mov	x16, sp\n"
"	str	x16, [x13, 248]\n"
	ALL_X ("stp")
	ALL_Q ("stp")
"	mov	sp, x29\n"
"	ldp	x19, x20, [sp, 16]\n"
"	ldp	x21, x22, [sp, 32]\n"
"	ldp	x23, x24, [sp, 48]\n"
"	ldp	x25, x26, [sp, 64]\n"
"	ldp	x27, x28, [sp, 80]\n"
"	ldp	d8, d9, [sp, 96]\n"
"	ldp	d10, d11, [sp, 112]\n"
"	ldp	d12, d13, [sp, 128]\n"
"	ldp	d14, d15, [sp, 144]\n"
"	ldp	x29, x30, [sp], 192\n"
"	ret\n"
"	.size	test, .-test\n"
);

static void
check (struct regs *a, struct regs *b, int from, int to, int qfrom, int qto)
{
  for (int i = from; i <= to; ++i)
    if (a->x[i] != b->x[i])
      abort ();
  for (int i = qfrom; i <= qto; ++i)
    if (a->q[i] != b->q[i])
      abort ();
}

int
main (void)
{
  for (int i = 0; i < 31; ++i)
    {
      start.x[i] = 0x1234567800000000 + i;
      result.x[i] = i >= 19 && i <= 27 ? start.x[i] : 0x8765432100000000 + i;
    }
  for (int i = 0; i < 32; ++i)
    {
      start.q[i] = ((unsigned __int128) 0xabcdef + i) << 64 | (0x55 + i);
      result.q[i] = (i >= 8 && i <= 23
		     ? start.q[i]
		     : ((unsigned __int128) 0xfedcba + i) << 64 | (0xaa + i));
    }

  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      frame_size = 1000000;
      memset (&inner, 0, sizeof (inner));
      memset (&end, 0, sizeof (end));
      memset (inner_args, 0, sizeof (inner_args));
      test ();
      /* Arguments, X8, the address of the variadic arguments, the speculation
	 tracker, the static chain and the call-saved registers.  */
      check (&start, &inner, 0, 9, 0, 23);
      check (&start, &inner, 15, 15, 0, 0);
      check (&start, &inner, 18, 27, 0, 0);
      if (inner.sp == start.sp || inner.sp % 16 != 0
	  || memcmp (args, inner_args, sizeof (args)) != 0)
	abort ();
      check (&result, &end, 0, 1, 0, 3);
      check (&result, &end, 19, 27, 8, 23);
      if (end.sp != start.sp)
	abort ();
    }
  return 0;
}
