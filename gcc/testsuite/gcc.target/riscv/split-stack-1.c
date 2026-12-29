/* Check which registers __morestack preserves, that it copies the arguments on
   the stack, that it stores the argument registers for va_arg, and that it
   returns to the caller of the function.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stdlib.h>
#include <string.h>

struct regs
{
  unsigned long x[32];
  unsigned long long f[32];
};

/* Only the assembler code uses some of these variables.  */
#define USED __attribute__ ((used))

/* The registers when the function starts, when it continues on the new segment,
   when it returns, and when its caller continues.  */
struct regs start USED, inner USED, result USED, end USED;
unsigned long args[4] USED = { 0x1111, 0x2222, 0x3333, 0x4444 };
unsigned long inner_args[4] USED;
/* What is directly below the arguments on the old stack.  */
unsigned long saved_args[8] USED;
unsigned long frame_size USED;

#if __riscv_xlen == 64
# define LOAD "	ld	"
# define STORE "	sd	"
# define WORD "8"
#else
# define LOAD "	lw	"
# define STORE "	sw	"
# define WORD "4"
#endif

/* Load or store registers with their place in struct regs at t1.  */
#define X(INSN, N) INSN "x" #N ", " #N "*" WORD "(t1)\n"
#define F(INSN, N) INSN "f" #N ", 32*" WORD "+" #N "*8(t1)\n"

/* s0 is not included: __morestack uses it for its own frame while the function
   runs.  */
#define SAVED_X(INSN)							\
  X (INSN, 9) X (INSN, 18) X (INSN, 19) X (INSN, 20) X (INSN, 21)	\
  X (INSN, 22) X (INSN, 23) X (INSN, 24) X (INSN, 25) X (INSN, 26)	\
  X (INSN, 27)
#define ALL_X(INSN)							\
  X (INSN, 7) X (INSN, 10) X (INSN, 11) X (INSN, 12) X (INSN, 13)	\
  X (INSN, 14) X (INSN, 15) X (INSN, 16) X (INSN, 17) X (INSN, 28)	\
  X (INSN, 29) SAVED_X (INSN)

#ifdef __riscv_float_abi_double
# define SAVED_F(INSN)							\
  F (INSN, 8) F (INSN, 9) F (INSN, 18) F (INSN, 19) F (INSN, 20)	\
  F (INSN, 21) F (INSN, 22) F (INSN, 23) F (INSN, 24) F (INSN, 25)	\
  F (INSN, 26) F (INSN, 27)
# define ALL_F(INSN)							\
  F (INSN, 10) F (INSN, 11) F (INSN, 12) F (INSN, 13) F (INSN, 14)	\
  F (INSN, 15) F (INSN, 16) F (INSN, 17) SAVED_F (INSN)
#else
# define SAVED_F(INSN)
# define ALL_F(INSN)
#endif

void test (void);

asm (
"	.text\n"
"	.p2align 2\n"
"	.type	test, @function\n"
"test:\n"
#ifdef __riscv_landing_pad
"	lpad	0\n"
#endif
"	addi	sp, sp, -512\n"
"	mv	t1, sp\n"
	X (STORE, 1) X (STORE, 8)
	SAVED_X (STORE)
	SAVED_F ("	fsd	")
/* The arguments on the stack.  */
"	addi	sp, sp, -32\n"
"	lla	t1, args\n"
	LOAD "a0, 0*" WORD "(t1)\n"
	LOAD "a1, 1*" WORD "(t1)\n"
	LOAD "a2, 2*" WORD "(t1)\n"
	LOAD "a3, 3*" WORD "(t1)\n"
	STORE "a0, 0*" WORD "(sp)\n"
	STORE "a1, 1*" WORD "(sp)\n"
	STORE "a2, 2*" WORD "(sp)\n"
	STORE "a3, 3*" WORD "(sp)\n"
/* The parameters of __morestack.  */
"	lla	t1, frame_size\n"
	LOAD "t1, 0(t1)\n"
"	sub	t5, sp, t1\n"
"	li	t6, 4*" WORD "\n"
"	lla	ra, .Lend\n"
"	lla	t1, start\n"
	X (STORE, 2)
	X (LOAD, 8)
	ALL_X (LOAD)
	ALL_F ("	fld	")
"	call	t0, __morestack\n"

/* The function continues here.  */
"	lla	t1, inner\n"
	X (STORE, 2)
	ALL_X (STORE)
	ALL_F ("	fsd	")
"	lla	t1, inner_args\n"
	LOAD "a0, 0*" WORD "(sp)\n"
	LOAD "a1, 1*" WORD "(sp)\n"
	LOAD "a2, 2*" WORD "(sp)\n"
	LOAD "a3, 3*" WORD "(sp)\n"
	STORE "a0, 0*" WORD "(t1)\n"
	STORE "a1, 1*" WORD "(t1)\n"
	STORE "a2, 2*" WORD "(t1)\n"
	STORE "a3, 3*" WORD "(t1)\n"
"	lla	t1, start\n"
	LOAD "t0, 2*" WORD "(t1)\n"
"	lla	t1, saved_args\n"
	LOAD "a0, -8*" WORD "(t0)\n"
	LOAD "a1, -7*" WORD "(t0)\n"
	LOAD "a2, -6*" WORD "(t0)\n"
	LOAD "a3, -5*" WORD "(t0)\n"
	LOAD "a4, -4*" WORD "(t0)\n"
	LOAD "a5, -3*" WORD "(t0)\n"
	LOAD "a6, -2*" WORD "(t0)\n"
	LOAD "a7, -1*" WORD "(t0)\n"
	STORE "a0, 0*" WORD "(t1)\n"
	STORE "a1, 1*" WORD "(t1)\n"
	STORE "a2, 2*" WORD "(t1)\n"
	STORE "a3, 3*" WORD "(t1)\n"
	STORE "a4, 4*" WORD "(t1)\n"
	STORE "a5, 5*" WORD "(t1)\n"
	STORE "a6, 6*" WORD "(t1)\n"
	STORE "a7, 7*" WORD "(t1)\n"
"	lla	t1, result\n"
	ALL_X (LOAD)
	ALL_F ("	fld	")
"	ret\n"

".Lend:\n"
"	lla	t1, end\n"
	X (STORE, 2)
	X (STORE, 8)
	ALL_X (STORE)
	ALL_F ("	fsd	")
"	lla	t1, start\n"
	LOAD "sp, 2*" WORD "(t1)\n"
"	addi	t1, sp, 32\n"
	X (LOAD, 1) X (LOAD, 8)
	SAVED_X (LOAD)
	SAVED_F ("	fld	")
"	addi	sp, t1, 512\n"
"	ret\n"
"	.size	test, .-test\n"
);

static void
check (struct regs *a, struct regs *b, int from, int to)
{
  for (int i = from; i <= to; ++i)
    if (a->x[i] != b->x[i])
      abort ();
}

static void
check_f (struct regs *a, struct regs *b, int from, int to)
{
#ifdef __riscv_float_abi_double
  for (int i = from; i <= to; ++i)
    if (a->f[i] != b->f[i])
      abort ();
#endif
}

int
main (void)
{
  for (int i = 0; i < 32; ++i)
    {
      int call_saved = i == 8 || i == 9 || (i >= 18 && i <= 27);

      start.x[i] = 0x12345600 + i;
      result.x[i] = call_saved ? start.x[i] : 0x65432100UL + i;
      start.f[i] = 0xabcdef00000055ULL + i;
      result.f[i] = call_saved ? start.f[i] : 0xfedcba000000aaULL + i;
    }

  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      frame_size = 1000000;
      memset (&inner, 0, sizeof (inner));
      memset (&end, 0, sizeof (end));
      memset (inner_args, 0, sizeof (inner_args));
      memset (saved_args, 0, sizeof (saved_args));
      test ();
      /* Arguments, the static chain (T2 or T3), the address of the variadic
	 arguments (T4) and the call-saved registers.  */
      check (&start, &inner, 7, 7);
      check (&start, &inner, 9, 29);
      check_f (&start, &inner, 8, 27);
      if (inner.x[2] == start.x[2] || inner.x[2] % 16 != 0
	  || memcmp (args, inner_args, sizeof (args)) != 0
	  || memcmp (&start.x[10], saved_args, sizeof (saved_args)) != 0)
	abort ();
      check (&result, &end, 8, 11);
      check (&result, &end, 18, 27);
      check_f (&result, &end, 8, 11);
      check_f (&result, &end, 18, 27);
      if (end.x[2] != start.x[2])
	abort ();
    }
  return 0;
}
