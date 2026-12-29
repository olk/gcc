/* Check which registers __morestack preserves, that it copies the arguments on
   the stack, and that it returns to the caller of the function.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "" } */
/* { dg-additional-options "-fsplit-stack" } */

#include <stdlib.h>
#include <string.h>

struct regs
{
  unsigned long r[32];
  unsigned long long f[32];
};

/* The code below knows the offsets.  */
struct data
{
  /* The registers when the function starts, when it continues on the new
     segment, when it returns, and when its caller continues.  */
  struct regs start, inner, result, end;
  /* Parameters of __morestack.  */
  unsigned long frame_size;
  unsigned long args_size;
  /* The arguments on the stack, and their copies.  */
  unsigned long args[4];
  unsigned long inner_args[4];
  /* The part of the old stack in which a variadic function looks for the
     arguments in registers.  */
  unsigned long area[8];
};

#define STR1(X) #X
#define STR(X) STR1 (X)

#if _MIPS_SIM == _ABIO32
# define R 4
# define NARGS 4		/* The number of registers for arguments.  */
# define L "lw"
# define S "sw"
# define LA "la"
# define ADDIU "addiu"
# define SUBU "subu"
/* The arguments on the stack are behind the area for those in registers.  */
# define ARGS 16
# define AREA "0"
# define CLEAR_AREA							\
  "	sw	$0, 0($29)\n"						\
  "	sw	$0, 4($29)\n"						\
  "	sw	$0, 8($29)\n"						\
  "	sw	$0, 12($29)\n"
# define LOAD_GP "	.cpload	$25\n"
#else
# define R 8
# define NARGS 8
# define L "ld"
# define S "sd"
# define LA "dla"
# define ADDIU "daddiu"
# define SUBU "dsubu"
# define ARGS 0
# define AREA "-64"
# define CLEAR_AREA
# define LOAD_GP "	.cpsetup $25, $2, test\n"
#endif

/* Offsets in the structure.  */
#define START "0"
#define INNER "1*(32*" STR (R) "+256)"
#define RESULT "2*(32*" STR (R) "+256)"
#define END "3*(32*" STR (R) "+256)"
#define REST(N) "4*(32*" STR (R) "+256)+" #N "*" STR (R)

/* Save or restore all registers except for $16, which contains the address of
   the structure, $30, which belongs to __morestack while the function runs,
   $31, and the parameters of __morestack.  */
#define GPR(INSN, N, WHERE)						\
  "	" INSN "	$" #N ", " WHERE "+" #N "*" STR (R) "($16)\n"
#define GPRS(INSN, WHERE)						\
  GPR (INSN, 2, WHERE) GPR (INSN, 3, WHERE) GPR (INSN, 4, WHERE)	\
  GPR (INSN, 5, WHERE) GPR (INSN, 6, WHERE) GPR (INSN, 7, WHERE)	\
  GPR (INSN, 8, WHERE) GPR (INSN, 9, WHERE) GPR (INSN, 10, WHERE)	\
  GPR (INSN, 11, WHERE) GPR (INSN, 15, WHERE) GPR (INSN, 17, WHERE)	\
  GPR (INSN, 18, WHERE) GPR (INSN, 19, WHERE) GPR (INSN, 20, WHERE)	\
  GPR (INSN, 21, WHERE) GPR (INSN, 22, WHERE) GPR (INSN, 23, WHERE)	\
  GPR (INSN, 25, WHERE) GPR (INSN, 28, WHERE)

#if defined __mips_hard_float && !defined __mips_single_float
# define FPR(INSN, N, WHERE)						\
  "	" INSN "	$f" #N ", " WHERE "+32*" STR (R) "+" #N "*8($16)\n"
# define FPRS_EVEN(INSN, WHERE)						\
  FPR (INSN, 0, WHERE) FPR (INSN, 2, WHERE) FPR (INSN, 12, WHERE)	\
  FPR (INSN, 14, WHERE) FPR (INSN, 20, WHERE) FPR (INSN, 22, WHERE)	\
  FPR (INSN, 24, WHERE) FPR (INSN, 26, WHERE) FPR (INSN, 28, WHERE)	\
  FPR (INSN, 30, WHERE)
# if _MIPS_SIM == _ABIO32
#  define FPRS(INSN, WHERE) FPRS_EVEN (INSN, WHERE)
# else
#  define FPRS(INSN, WHERE)						\
  FPRS_EVEN (INSN, WHERE)						\
  FPR (INSN, 13, WHERE) FPR (INSN, 15, WHERE) FPR (INSN, 16, WHERE)	\
  FPR (INSN, 17, WHERE) FPR (INSN, 18, WHERE) FPR (INSN, 19, WHERE)	\
  FPR (INSN, 25, WHERE) FPR (INSN, 27, WHERE) FPR (INSN, 29, WHERE)	\
  FPR (INSN, 31, WHERE)
# endif
#else
# define FPRS(INSN, WHERE)
#endif

/* The frame of the function test: 48 bytes for arguments, and the saved
   registers.  */
#define SLOT(INSN, REG, N) "	" INSN "	" REG ", 48+" #N "*8($29)\n"
#if defined __mips_hard_float && !defined __mips_single_float
# define FSLOT(INSN, REG, N) SLOT (INSN, REG, N)
#else
# define FSLOT(INSN, REG, N)
#endif
#define SAVED(GINSN, FINSN)						\
  SLOT (GINSN, "$16", 1) SLOT (GINSN, "$17", 2) SLOT (GINSN, "$18", 3)	\
  SLOT (GINSN, "$19", 4) SLOT (GINSN, "$20", 5) SLOT (GINSN, "$21", 6)	\
  SLOT (GINSN, "$22", 7) SLOT (GINSN, "$23", 8) SLOT (GINSN, "$30", 9)	\
  SLOT (GINSN, "$31", 10)						\
  FSLOT (FINSN, "$f20", 11) FSLOT (FINSN, "$f22", 12)			\
  FSLOT (FINSN, "$f24", 13) FSLOT (FINSN, "$f26", 14)			\
  FSLOT (FINSN, "$f28", 15) FSLOT (FINSN, "$f30", 16)
#if _MIPS_SIM == _ABIO32
# define SAVED_ODD(FINSN)
#else
# define SAVED_ODD(FINSN)						\
  FSLOT (FINSN, "$f25", 17) FSLOT (FINSN, "$f27", 18)			\
  FSLOT (FINSN, "$f29", 19) FSLOT (FINSN, "$f31", 20)
#endif

#define COPY(TO, FROM)							\
  "	" L "	$8, " FROM "\n"						\
  "	nop\n"								\
  "	" S "	$8, " TO "\n"

void test (struct data *);

asm (
"	.text\n"
"	.align	2\n"
"	.set	push\n"
"	.set	nomips16\n"
"	.set	nomicromips\n"
"	.set	noreorder\n"
"	.globl	test\n"
"	.type	test, @function\n"
"	.ent	test\n"
"test:\n"
	LOAD_GP
"	" ADDIU "	$29, $29, -224\n"
	SAVED (S, "s.d")
	SAVED_ODD ("s.d")
	/* The old value of $28 that .cpsetup has put into $2.  */
	SLOT (S, "$2", 0)
"	move	$16, $4\n"

/* The arguments on the stack.  */
	CLEAR_AREA
	COPY (STR (ARGS) "($29)", REST (2) "($16)")
	COPY (STR (ARGS) "+" STR (R) "($29)", REST (3) "($16)")
	COPY (STR (ARGS) "+2*" STR (R) "($29)", REST (4) "($16)")
	COPY (STR (ARGS) "+3*" STR (R) "($29)", REST (5) "($16)")

/* The parameters of __morestack.  */
"	" LA "	$24, __morestack\n"
"	" LA "	$31, .Lend\n"
"	" L "	$12, " REST (0) "($16)\n"
"	" L "	$13, " REST (1) "($16)\n"
"	" SUBU "	$12, $29, $12\n"
"	" S "	$29, " START "+29*" STR (R) "($16)\n"
	FPRS ("l.d", START)
	GPRS (L, START)
	GPR (L, 30, START)
"	jalr	$14, $24\n"
"	nop\n"

/* The function continues here.  */
	GPRS (S, INNER)
	FPRS ("s.d", INNER)
"	" S "	$29, " INNER "+29*" STR (R) "($16)\n"
"	" S "	$31, " INNER "+31*" STR (R) "($16)\n"
	COPY (REST (6) "($16)", STR (ARGS) "($29)")
	COPY (REST (7) "($16)", STR (ARGS) "+" STR (R) "($29)")
	COPY (REST (8) "($16)", STR (ARGS) "+2*" STR (R) "($29)")
	COPY (REST (9) "($16)", STR (ARGS) "+3*" STR (R) "($29)")
"	" L "	$9, " START "+29*" STR (R) "($16)\n"
"	nop\n"
	COPY (REST (10) "($16)", AREA "($9)")
	COPY (REST (11) "($16)", AREA "+" STR (R) "($9)")
	COPY (REST (12) "($16)", AREA "+2*" STR (R) "($9)")
	COPY (REST (13) "($16)", AREA "+3*" STR (R) "($9)")
#if _MIPS_SIM != _ABIO32
	COPY (REST (14) "($16)", AREA "+4*" STR (R) "($9)")
	COPY (REST (15) "($16)", AREA "+5*" STR (R) "($9)")
	COPY (REST (16) "($16)", AREA "+6*" STR (R) "($9)")
	COPY (REST (17) "($16)", AREA "+7*" STR (R) "($9)")
#endif
	FPRS ("l.d", RESULT)
	GPRS (L, RESULT)
"	jr	$31\n"
"	nop\n"

".Lend:\n"
	GPRS (S, END)
	GPR (S, 30, END)
	FPRS ("s.d", END)
"	" S "	$29, " END "+29*" STR (R) "($16)\n"
	SAVED (L, "l.d")
	SAVED_ODD ("l.d")
#if _MIPS_SIM != _ABIO32
	SLOT (L, "$28", 0)
#endif
"	nop\n"
"	jr	$31\n"
"	" ADDIU "	$29, $29, 224\n"
"	.end	test\n"
"	.size	test, .-test\n"
"	.set	pop\n"
);

static struct data d;

static void NOCOMPRESSION
check (struct regs *a, struct regs *b, int from, int to)
{
  for (int i = from; i <= to; ++i)
    if (a->r[i] != b->r[i])
      abort ();
}

static void NOCOMPRESSION
check_float (struct regs *a, struct regs *b, int from, int to)
{
#if defined __mips_hard_float && !defined __mips_single_float
  for (int i = from; i <= to; i += _MIPS_SIM == _ABIO32 ? 2 : 1)
    if (a->f[i] != b->f[i])
      abort ();
#endif
}

int NOCOMPRESSION
main (void)
{
  /* The first call allocates a segment, the others use it again.  */
  for (int i = 0; i < 4; ++i)
    {
      memset (&d, 0, sizeof (d));
      for (int j = 0; j < 32; ++j)
	{
	  int saved = (j >= 17 && j <= 23) || j == 30 || (R == 8 && j == 28);

	  d.start.r[j] = (0x12345600UL << (R * 8 - 32)) + j;
	  d.result.r[j] = (saved
			   ? d.start.r[j] : (0x65432100UL << (R * 8 - 32)) + j);
	  d.start.f[j] = 0xabcdef0055000000ULL + j;
	  d.result.f[j] = (j >= (R == 8 ? 24 : 20)
			   ? d.start.f[j] : 0xfedcba00aa000000ULL + j);
	}
      for (int j = 0; j < 4; ++j)
	d.args[j] = 0x1111 * (j + 1);
      d.frame_size = 1000000;
      /* With o32, bit 0 tells that the function is variadic.  */
      d.args_size = ARGS + 4 * R + (R == 4 ? i & 1 : 0);
      test (&d);

      /* The address of the variadic arguments, register arguments, the static
	 chain, the address of the function, the global pointer and the
	 call-saved registers.  */
      check (&d.start, &d.inner, 2, 2);
      check (&d.start, &d.inner, 4, 3 + NARGS);
      check (&d.start, &d.inner, 15, 15);
      check (&d.start, &d.inner, 17, 23);
      check (&d.start, &d.inner, 25, 25);
      check (&d.start, &d.inner, 28, 28);
      check_float (&d.start, &d.inner, 12, R == 8 ? 19 : 14);
      check_float (&d.start, &d.inner, R == 8 ? 24 : 20, R == 8 ? 31 : 30);
      if (d.inner.r[29] - d.start.r[29] < 1000000
	  || d.inner.r[29] % (R == 8 ? 16 : 8) != 0
	  || memcmp (d.args, d.inner_args, sizeof (d.args)) != 0)
	abort ();
      if (memcmp (d.area, &d.start.r[4], NARGS * R) == 0
	  ? R == 4 && (i & 1) == 0 : R == 8 || (i & 1) != 0)
	abort ();

      /* Results (o32 uses $4 and $5 for complex numbers without an FPU), and
	 the registers that belong to the caller.  */
      check (&d.result, &d.end, 2, R == 8 ? 3 : 5);
      check (&d.start, &d.end, 17, 23);
      check (&d.start, &d.end, 28, 28);
      check (&d.start, &d.end, 30, 30);
      check_float (&d.result, &d.end, 0, 0);
      check_float (&d.result, &d.end, 2, 2);
      check_float (&d.start, &d.end, R == 8 ? 24 : 20, R == 8 ? 31 : 30);
      if (d.end.r[29] != d.start.r[29])
	abort ();
    }
  return 0;
}
