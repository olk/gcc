/* Check which registers __morestack preserves, that it copies the arguments on
   the stack, that it stores the argument registers for va_arg, that it returns
   to the caller of the function, and the stack limit.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */
/* { dg-additional-options "-Wl,--wrap=pthread_sigmask" } */

#include <signal.h>
#include <stdlib.h>
#include <string.h>

/* The stack limit is in R[1].  */

struct regs
{
  unsigned long r[32];
  unsigned long f[32];
};

/* The assembler code uses the variables.  */
#define USED __attribute__ ((used))

/* The registers when the function starts, when it continues on the new segment,
   when it returns, and when its caller continues.  */
struct regs start USED, inner USED, result USED, end USED;
unsigned long args[4] USED = { 0x1111, 0x2222, 0x3333, 0x4444 };
unsigned long inner_args[4] USED, register_args[8] USED;
unsigned long frame_size USED;

/* Load or store most registers.  $t0 contains the address.  */
#define ALL_R(INSN)							\
  "	" INSN "	$a0, $t0, 32\n"					\
  "	" INSN "	$a1, $t0, 40\n"					\
  "	" INSN "	$a2, $t0, 48\n"					\
  "	" INSN "	$a3, $t0, 56\n"					\
  "	" INSN "	$a4, $t0, 64\n"					\
  "	" INSN "	$a5, $t0, 72\n"					\
  "	" INSN "	$a6, $t0, 80\n"					\
  "	" INSN "	$a7, $t0, 88\n"					\
  "	" INSN "	$t7, $t0, 152\n"				\
  "	" INSN "	$t8, $t0, 160\n"				\
  "	" INSN "	$s0, $t0, 184\n"				\
  "	" INSN "	$s1, $t0, 192\n"				\
  "	" INSN "	$s2, $t0, 200\n"				\
  "	" INSN "	$s3, $t0, 208\n"				\
  "	" INSN "	$s4, $t0, 216\n"				\
  "	" INSN "	$s5, $t0, 224\n"				\
  "	" INSN "	$s6, $t0, 232\n"				\
  "	" INSN "	$s7, $t0, 240\n"				\
  "	" INSN "	$s8, $t0, 248\n"

/* Store the stack limit and the registers that the test does not change.  */
#define STORE_FIXED							\
  "	ld.d	$t1, $tp, -8\n"						\
  "	st.d	$t1, $t0, 8\n"						\
  "	st.d	$tp, $t0, 16\n"						\
  "	st.d	$sp, $t0, 24\n"						\
  "	st.d	$r21, $t0, 168\n"					\
  "	st.d	$fp, $t0, 176\n"

#ifdef __loongarch_double_float
# define ALL_F(INSN)							\
  "	" INSN "	$fa0, $t0, 256\n"				\
  "	" INSN "	$fa1, $t0, 264\n"				\
  "	" INSN "	$fa2, $t0, 272\n"				\
  "	" INSN "	$fa3, $t0, 280\n"				\
  "	" INSN "	$fa4, $t0, 288\n"				\
  "	" INSN "	$fa5, $t0, 296\n"				\
  "	" INSN "	$fa6, $t0, 304\n"				\
  "	" INSN "	$fa7, $t0, 312\n"				\
  "	" INSN "	$fs0, $t0, 448\n"				\
  "	" INSN "	$fs1, $t0, 456\n"				\
  "	" INSN "	$fs2, $t0, 464\n"				\
  "	" INSN "	$fs3, $t0, 472\n"				\
  "	" INSN "	$fs4, $t0, 480\n"				\
  "	" INSN "	$fs5, $t0, 488\n"				\
  "	" INSN "	$fs6, $t0, 496\n"				\
  "	" INSN "	$fs7, $t0, 504\n"
#else
# define ALL_F(INSN)
#endif

/* The call-saved registers in the frame of test.  */
#define CALL_SAVED(INSN)						\
  "	" INSN ".d	$ra, $sp, 0\n"					\
  "	" INSN ".d	$fp, $sp, 8\n"					\
  "	" INSN ".d	$s0, $sp, 16\n"					\
  "	" INSN ".d	$s1, $sp, 24\n"					\
  "	" INSN ".d	$s2, $sp, 32\n"					\
  "	" INSN ".d	$s3, $sp, 40\n"					\
  "	" INSN ".d	$s4, $sp, 48\n"					\
  "	" INSN ".d	$s5, $sp, 56\n"					\
  "	" INSN ".d	$s6, $sp, 64\n"					\
  "	" INSN ".d	$s7, $sp, 72\n"					\
  "	" INSN ".d	$s8, $sp, 80\n"
#ifdef __loongarch_double_float
# define CALL_SAVED_F(INSN)						\
  "	" INSN "	$fs0, $sp, 88\n"				\
  "	" INSN "	$fs1, $sp, 96\n"				\
  "	" INSN "	$fs2, $sp, 104\n"				\
  "	" INSN "	$fs3, $sp, 112\n"				\
  "	" INSN "	$fs4, $sp, 120\n"				\
  "	" INSN "	$fs5, $sp, 128\n"				\
  "	" INSN "	$fs6, $sp, 136\n"				\
  "	" INSN "	$fs7, $sp, 144\n"
#else
# define CALL_SAVED_F(INSN)
#endif

void test (void);

asm (
"	.text\n"
"	.align	2\n"
"	.type	test, @function\n"
"test:\n"
"	addi.d	$sp, $sp, -160\n"
	CALL_SAVED ("st")
	CALL_SAVED_F ("fst.d")
"	move	$fp, $sp\n"
/* The arguments on the stack.  */
"	addi.d	$sp, $sp, -32\n"
"	la.local	$t0, args\n"
"	ld.d	$t1, $t0, 0\n"
"	ld.d	$t2, $t0, 8\n"
"	ld.d	$t3, $t0, 16\n"
"	ld.d	$t4, $t0, 24\n"
"	st.d	$t1, $sp, 0\n"
"	st.d	$t2, $sp, 8\n"
"	st.d	$t3, $sp, 16\n"
"	st.d	$t4, $sp, 24\n"
"	la.local	$t0, start\n"
	STORE_FIXED
	ALL_R ("ld.d")
	ALL_F ("fld.d")
/* The parameters of __morestack.  */
"	la.local	$t0, frame_size\n"
"	ld.d	$t0, $t0, 0\n"
"	sub.d	$t4, $sp, $t0\n"
"	li.d	$t5, 32\n"
"	la.local	$t6, .Linner\n"
"	la.local	$ra, .Lend\n"
"	b	__morestack\n"

/* The function continues here.  */
".Linner:\n"
"	la.local	$t0, inner\n"
	STORE_FIXED
	ALL_R ("st.d")
	ALL_F ("fst.d")
"	la.local	$t0, inner_args\n"
"	ld.d	$t1, $sp, 0\n"
"	ld.d	$t2, $sp, 8\n"
"	ld.d	$t3, $sp, 16\n"
"	ld.d	$t4, $sp, 24\n"
"	st.d	$t1, $t0, 0\n"
"	st.d	$t2, $t0, 8\n"
"	st.d	$t3, $t0, 16\n"
"	st.d	$t4, $t0, 24\n"
/* The words below the arguments on the old stack.  */
"	la.local	$t0, start\n"
"	ld.d	$t1, $t0, 24\n"
"	addi.d	$t1, $t1, -64\n"
"	la.local	$t2, register_args\n"
"	li.d	$t3, 8\n"
".Lcopy:\n"
"	ld.d	$t4, $t1, 0\n"
"	st.d	$t4, $t2, 0\n"
"	addi.d	$t1, $t1, 8\n"
"	addi.d	$t2, $t2, 8\n"
"	addi.d	$t3, $t3, -1\n"
"	bnez	$t3, .Lcopy\n"
"	la.local	$t0, result\n"
	ALL_R ("ld.d")
	ALL_F ("fld.d")
"	jr	$ra\n"

".Lend:\n"
"	la.local	$t0, end\n"
	STORE_FIXED
	ALL_R ("st.d")
	ALL_F ("fst.d")
"	move	$sp, $fp\n"
	CALL_SAVED ("ld")
	CALL_SAVED_F ("fld.d")
"	addi.d	$sp, $sp, 160\n"
"	jr	$ra\n"
"	.size	test, .-test\n"
);

/* __morestack calls this function.  Change all registers that a function may
   change.  */

extern int __real_pthread_sigmask (int, const sigset_t *, sigset_t *);

int __attribute__ ((no_split_stack, used))
__wrap_pthread_sigmask (int how, const sigset_t *set, sigset_t *old)
{
  int res = __real_pthread_sigmask (how, set, old);

  asm volatile (
"	.irp	r, a0, a1, a2, a3, a4, a5, a6, a7, t0, t1, t2, t3, t4, "
"t5, t6, t7, t8\n"
"	li.d	$\\r, -1\n"
"	.endr\n"
#ifdef __loongarch_double_float
"	.irp	r, 0, 1, 2, 3, 4, 5, 6, 7\n"
"	movgr2fr.d	$fa\\r, $zero\n"
"	.endr\n"
"	.irp	r, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15\n"
"	movgr2fr.d	$ft\\r, $zero\n"
"	.endr\n"
#endif
    : : : "$a0", "$a1", "$a2", "$a3", "$a4", "$a5", "$a6", "$a7", "$t0",
	  "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7", "$t8"
#ifdef __loongarch_double_float
	  , "$f0", "$f1", "$f2", "$f3", "$f4", "$f5", "$f6", "$f7", "$f8",
	  "$f9", "$f10", "$f11", "$f12", "$f13", "$f14", "$f15", "$f16",
	  "$f17", "$f18", "$f19", "$f20", "$f21", "$f22", "$f23"
#endif
  );
  return res;
}

/* Compare the registers FROM to TO.  */

static void
check (const unsigned long *a, const unsigned long *b, int from, int to)
{
  for (int i = from; i <= to; ++i)
    if (a[i] != b[i])
      abort ();
}

static void
check_f (const unsigned long *a __attribute__ ((unused)),
	 const unsigned long *b __attribute__ ((unused)),
	 int from __attribute__ ((unused)), int to __attribute__ ((unused)))
{
#ifdef __loongarch_double_float
  check (a, b, from, to);
#endif
}

int
main (void)
{
  for (int i = 0; i < 32; ++i)
    {
      start.r[i] = 0x1234567800000000 + i;
      result.r[i] = i >= 23 ? start.r[i] : 0x8765432100000000 + i;
      start.f[i] = 0xabcdef0000000000 + i;
      result.f[i] = i >= 24 ? start.f[i] : 0xfedcba0000000000 + i;
    }

  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      unsigned long space;

      frame_size = 1000000;
      memset (&inner, 0, sizeof (inner));
      memset (&end, 0, sizeof (end));
      memset (inner_args, 0, sizeof (inner_args));
      memset (register_args, 0, sizeof (register_args));
      test ();

      /* $tp, the arguments, the address of the variadic arguments, the static
	 chain, $r21 and the call-saved registers.  */
      check (start.r, inner.r, 2, 2);
      check (start.r, inner.r, 4, 11);
      check (start.r, inner.r, 19, 21);
      check (start.r, inner.r, 23, 31);
      check_f (start.f, inner.f, 0, 7);
      check_f (start.f, inner.f, 24, 31);
      if (inner.r[3] == start.r[3] || inner.r[3] % 16 != 0
	  || memcmp (args, inner_args, sizeof (args)) != 0
	  || memcmp (&start.r[4], register_args, sizeof (register_args)) != 0)
	abort ();

      /* The result, the call-saved registers and the fixed ones.  */
      check (result.r, end.r, 4, 5);
      check (result.r, end.r, 23, 31);
      check_f (result.f, end.f, 0, 1);
      check_f (result.f, end.f, 24, 31);
      check (start.r, end.r, 2, 3);
      check (start.r, end.r, 21, 22);

      /* The space above the limit.  libgcc assumes that the initial stack has
	 16 KiB.  */
      space = inner.r[3] - inner.r[1];
      if (space < frame_size || space > frame_size + 0x20000)
	abort ();
      space = end.r[3] - end.r[1];
      if (space > 0x4000 || (i > 0 && start.r[1] != end.r[1]))
	abort ();
    }
  return 0;
}
