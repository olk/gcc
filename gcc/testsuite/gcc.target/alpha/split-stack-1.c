/* Check which registers __morestack preserves, where a variadic function finds
   them, that the arguments on the stack are copied, and that __morestack
   returns to the caller of the function.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#include <stdlib.h>
#include <string.h>

struct regs
{
  unsigned long r[32];
  unsigned long f[32];
};

#define USED __attribute__ ((used))

/* The registers when the function starts, when it continues on the new segment,
   when it returns, and when its caller continues.  */
struct regs start USED, inner USED, result USED, end USED;
unsigned long args[4] USED = { 0x1111, 0x2222, 0x3333, 0x4444 };
unsigned long inner_args[4] USED;
/* What __morestack stores below the arguments on the old stack.  */
unsigned long saved[12] USED;
unsigned long frame_size USED;

/* Load or store registers.  $28 contains the address of a struct regs.  */
#define R(INSN, N) "	" INSN "	$" #N ", " #N "*8($28)\n"
#define F(INSN, N) "	" INSN "	$f" #N ", 256+" #N "*8($28)\n"

/* The registers for arguments, and those that a function has to preserve.  */
#define ARGS_R(INSN)							\
  R (INSN, 16) R (INSN, 17) R (INSN, 18) R (INSN, 19) R (INSN, 20)	\
  R (INSN, 21)
#define ARGS_F(INSN)							\
  F (INSN, 16) F (INSN, 17) F (INSN, 18) F (INSN, 19) F (INSN, 20)	\
  F (INSN, 21)
#define SAVED_R(INSN)							\
  R (INSN, 9) R (INSN, 10) R (INSN, 11) R (INSN, 12) R (INSN, 13)	\
  R (INSN, 14) R (INSN, 15)
#define SAVED_F(INSN)							\
  F (INSN, 2) F (INSN, 3) F (INSN, 4) F (INSN, 5) F (INSN, 6)		\
  F (INSN, 7) F (INSN, 8) F (INSN, 9)

/* Copy the quadword at offset FROM of register A to offset TO of $28.  */
#define COPY(A, FROM, TO)						\
  "	ldq	$0, " #FROM "(" A ")\n"					\
  "	stq	$0, " #TO "($28)\n"

void test (void);

asm (
"	.text\n"
"	.align	4\n"
"	.type	test, @function\n"
"	.usepv	test, std\n"
"test:\n"
"	ldgp	$29, 0($27)\n"
"	lda	$30, -528($30)\n"
"	mov	$30, $28\n"
	R ("stq", 26)
	SAVED_R ("stq")
	SAVED_F ("stt")
/* The arguments on the stack.  */
"	lda	$30, -32($30)\n"
"	mov	$30, $28\n"
"	lda	$1, args\n"
	COPY ("$1", 0, 0)
	COPY ("$1", 8, 8)
	COPY ("$1", 16, 16)
	COPY ("$1", 24, 24)
/* The parameters of __morestack.  */
"	lda	$1, frame_size\n"
"	ldq	$1, 0($1)\n"
"	subq	$30, $1, $22\n"
"	lda	$23, 32($31)\n"
"	lda	$24, $Linner\n"
"	lda	$26, $Lend\n"
"	mov	$30, $8\n"
"	lda	$28, start\n"
	R ("stq", 8)
	R ("stq", 29)
	R ("stq", 30)
	R ("ldq", 1)
	ARGS_R ("ldq")
	ARGS_F ("ldt")
	SAVED_R ("ldq")
	SAVED_F ("ldt")
"	jmp	$31, __morestack\n"

/* The function continues here.  */
"$Linner:\n"
"	lda	$28, inner\n"
	R ("stq", 1)
	R ("stq", 8)
	R ("stq", 29)
	R ("stq", 30)
	ARGS_R ("stq")
	ARGS_F ("stt")
"	lda	$28, inner_args\n"
	COPY ("$30", 0, 0)
	COPY ("$30", 8, 8)
	COPY ("$30", 16, 16)
	COPY ("$30", 24, 24)
"	lda	$28, saved\n"
	COPY ("$8", -96, 0)
	COPY ("$8", -88, 8)
	COPY ("$8", -80, 16)
	COPY ("$8", -72, 24)
	COPY ("$8", -64, 32)
	COPY ("$8", -56, 40)
	COPY ("$8", -48, 48)
	COPY ("$8", -40, 56)
	COPY ("$8", -32, 64)
	COPY ("$8", -24, 72)
	COPY ("$8", -16, 80)
	COPY ("$8", -8, 88)
/* Change the registers that a function need not preserve.  */
"	lda	$28, result\n"
	R ("ldq", 0) R ("ldq", 1) R ("ldq", 2) R ("ldq", 3) R ("ldq", 4)
	R ("ldq", 5) R ("ldq", 6) R ("ldq", 7) R ("ldq", 8)
	R ("ldq", 22) R ("ldq", 23) R ("ldq", 24) R ("ldq", 25) R ("ldq", 27)
	R ("ldq", 29)
	F ("ldt", 0) F ("ldt", 1) F ("ldt", 10) F ("ldt", 11) F ("ldt", 12)
	F ("ldt", 13) F ("ldt", 14) F ("ldt", 15) F ("ldt", 22) F ("ldt", 23)
	F ("ldt", 24) F ("ldt", 25) F ("ldt", 26) F ("ldt", 27) F ("ldt", 28)
	F ("ldt", 29) F ("ldt", 30)
	ARGS_R ("ldq")
	ARGS_F ("ldt")
"	ret	$31, ($26), 1\n"

"$Lend:\n"
"	lda	$28, end\n"
	R ("stq", 0)
	R ("stq", 1)
	R ("stq", 29)
	R ("stq", 30)
	F ("stt", 0)
	F ("stt", 1)
	SAVED_R ("stq")
	SAVED_F ("stt")
"	lda	$28, 32($30)\n"
	R ("ldq", 26)
	SAVED_R ("ldq")
	SAVED_F ("ldt")
"	lda	$30, 528($28)\n"
"	ret	$31, ($26), 1\n"
"	.size	test, .-test\n"
);

static void
check (unsigned long *a, unsigned long *b, int from, int to)
{
  for (int i = from; i <= to; ++i)
    if (a[i] != b[i])
      abort ();
}

int
main (void)
{
  for (int i = 0; i < 32; ++i)
    {
      start.r[i] = 0x1234567800000000 + i;
      start.f[i] = 0xabcdef0000000000 + i;
      result.r[i] = 0x8765432100000000 + i;
      result.f[i] = 0xfedcba9000000000 + i;
    }

  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      frame_size = 1000000;
      memset (&inner, 0, sizeof (inner));
      memset (&end, 0, sizeof (end));
      memset (inner_args, 0, sizeof (inner_args));
      memset (saved, 0, sizeof (saved));
      test ();
      /* The static chain, the address of the arguments on the stack, the
	 arguments in registers and the GP.  */
      check (start.r, inner.r, 1, 1);
      check (start.r, inner.r, 8, 8);
      check (start.r, inner.r, 16, 21);
      check (start.f, inner.f, 16, 21);
      check (start.r, inner.r, 29, 29);
      if (inner.r[30] == start.r[30] || inner.r[30] % 16 != 0)
	abort ();
      check (args, inner_args, 0, 3);
      check (start.f + 16, saved, 0, 5);
      check (start.r + 16, saved + 6, 0, 5);
      check (result.r, end.r, 0, 1);
      check (result.f, end.f, 0, 1);
      check (start.r, end.r, 9, 15);
      check (start.f, end.f, 2, 9);
      check (start.r, end.r, 29, 30);
    }
  return 0;
}
