/* Check which registers __morestack preserves, that it copies the arguments on
   the stack, and that it returns to the caller of the function.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */
/* { dg-additional-options "-Wl,--wrap=__generic_morestack" } */
/* { dg-additional-options "-Wl,--wrap=__generic_releasestack" } */
/* { dg-additional-options "-Wl,--wrap=__morestack_block_signals" } */
/* { dg-additional-options "-Wl,--wrap=__morestack_unblock_signals" } */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct regs
{
  unsigned int r[13];
  unsigned int sp;
  unsigned long long d[16];
};

/* The registers when the function starts, when it continues on the new segment,
   when it returns, and when its caller continues.  The function gets the
   address of this structure and the values in args on the stack.  */

struct data
{
  struct regs start, inner, result, end;
  unsigned int inner_args[4];
  /* The words below the arguments on the old stack.  */
  unsigned int below[4];
};

#define STR1(X) #X
#define STR(X) STR1 (X)
#define REGS_SIZE 184
#define SP_OFFSET 52
#define D_OFFSET 56
#define START 0
#define INNER 184
#define RESULT 368
#define END 552
#define INNER_ARGS 736
#define BELOW 752

/* Test these values, because assembler code cannot use offsetof.  */
_Static_assert (sizeof (struct regs) == REGS_SIZE
		&& offsetof (struct regs, sp) == SP_OFFSET
		&& offsetof (struct regs, d) == D_OFFSET
		&& offsetof (struct data, inner) == INNER
		&& offsetof (struct data, result) == RESULT
		&& offsetof (struct data, end) == END
		&& offsetof (struct data, inner_args) == INNER_ARGS
		&& offsetof (struct data, below) == BELOW, "offsets");

#ifdef __ARM_FP
# define VFP(X) X
# define VFP_FLAG "1"
#else
# define VFP(X)
# define VFP_FLAG "0"
#endif
#ifdef __thumb__
# define THUMB_FUNC "	.thumb_func\n"
# define THUMB_BIT "1"
#else
# define THUMB_FUNC
# define THUMB_BIT "0"
#endif

void test (struct data *data, unsigned int frame_size, int arg3, int arg4);

asm (
"	.syntax	unified\n"
"	.text\n"
"	.p2align 2\n"
"	.type	test, %function\n"
	THUMB_FUNC
"test:\n"
"	push	{r4, r5, r6, r7, r8, r9, r10, r11, ip, lr}\n"
	VFP ("	vpush	{d8-d15}\n")
/* The arguments on the stack.  */
"	push	{r0, r1, r2, r3}\n"
"	mov	lr, r0\n"
"	mov	r1, sp\n"
"	str	r1, [lr, #" STR (START + SP_OFFSET) "]\n"
	VFP ("	add	r1, lr, #" STR (START + D_OFFSET) "\n")
	VFP ("	vldmia	r1, {d0-d15}\n")
"	ldmia	lr, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, ip}\n"

/* This is what the compiler generates, except for the return address.  */
"	adr	lr, .Lend\n"
"	add	lr, lr, #" THUMB_BIT "\n"
"	push	{r0, r1, r2, r3}\n"
"	push	{r4, r5, ip, lr}\n"
"	ldr	r4, [sp, #36]\n"
"	mov	r5, #16 + " VFP_FLAG "\n"
"	bl	__morestack\n"

/* The function continues here.  */
"	push	{r12, lr}\n"
"	ldr	lr, [sp, #8]\n"
"	add	lr, lr, #" STR (INNER) "\n"
"	stmia	lr, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, ip}\n"
"	add	r0, sp, #8\n"
"	str	r0, [lr, #" STR (SP_OFFSET) "]\n"
	VFP ("	add	r1, lr, #" STR (D_OFFSET) "\n")
	VFP ("	vstmia	r1, {d0-d15}\n")
"	ldr	lr, [sp, #8]\n"
"	ldmia	r0, {r0, r1, r2, r3}\n"
"	add	ip, lr, #" STR (INNER_ARGS) "\n"
"	stmia	ip, {r0, r1, r2, r3}\n"
"	ldr	r0, [lr, #" STR (START + SP_OFFSET) "]\n"
"	ldmdb	r0, {r0, r1, r2, r3}\n"
"	add	ip, lr, #" STR (BELOW) "\n"
"	stmia	ip, {r0, r1, r2, r3}\n"
/* Change the registers that a function need not preserve.  */
"	add	lr, lr, #" STR (RESULT) "\n"
	VFP ("	add	r1, lr, #" STR (D_OFFSET) "\n")
	VFP ("	vldmia	r1, {d0-d7}\n")
"	ldmia	lr, {r0, r1, r2, r3}\n"
"	ldr	ip, [lr, #48]\n"
"	ldr	lr, [sp, #4]\n"
"	add	sp, sp, #8\n"
"	bx	lr\n"

"	.p2align 2\n"
".Lend:\n"
"	ldr	lr, [sp]\n"
"	add	lr, lr, #" STR (END) "\n"
"	stmia	lr, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, r10, r11, ip}\n"
"	mov	r1, sp\n"
"	str	r1, [lr, #" STR (SP_OFFSET) "]\n"
	VFP ("	add	r1, lr, #" STR (D_OFFSET) "\n")
	VFP ("	vstmia	r1, {d0-d15}\n")
"	add	sp, sp, #16\n"
	VFP ("	vpop	{d8-d15}\n")
"	pop	{r4, r5, r6, r7, r8, r9, r10, r11, ip, pc}\n"
"	.size	test, .-test\n"
);

/* __morestack calls these functions.  Let them change all registers that a
   function need not preserve, except for the result in r0.  */

#define WRAP(NAME)							\
asm (									\
"	.text\n"							\
"	.p2align 2\n"							\
"	.global	__wrap_" #NAME "\n"					\
"	.type	__wrap_" #NAME ", %function\n"				\
	THUMB_FUNC							\
"__wrap_" #NAME ":\n"							\
"	push	{r4, lr}\n"						\
"	bl	__real_" #NAME "\n"					\
"	mov	r1, #0x99\n"						\
"	mov	r2, #0x99\n"						\
"	mov	r3, #0x99\n"						\
"	mov	ip, #0x99\n"						\
	VFP ("	vmov	d0, r1, r2\n")					\
	VFP ("	vmov	d1, r1, r2\n")					\
	VFP ("	vmov	d2, r1, r2\n")					\
	VFP ("	vmov	d3, r1, r2\n")					\
	VFP ("	vmov	d4, r1, r2\n")					\
	VFP ("	vmov	d5, r1, r2\n")					\
	VFP ("	vmov	d6, r1, r2\n")					\
	VFP ("	vmov	d7, r1, r2\n")					\
"	pop	{r4, pc}\n"						\
"	.size	__wrap_" #NAME ", .-__wrap_" #NAME "\n")

WRAP (__generic_morestack);
WRAP (__generic_releasestack);
WRAP (__morestack_block_signals);
WRAP (__morestack_unblock_signals);

static void
check (struct regs *a, struct regs *b, int from, int to, int dfrom, int dto)
{
  for (int i = from; i <= to; ++i)
    if (a->r[i] != b->r[i])
      abort ();
#ifdef __ARM_FP
  for (int i = dfrom; i <= dto; ++i)
    if (a->d[i] != b->d[i])
      abort ();
#else
  (void) dfrom;
  (void) dto;
#endif
}

int
main (void)
{
  struct data data;

  memset (&data, 0, sizeof (data));
  for (int i = 0; i < 13; ++i)
    {
      data.start.r[i] = 0x12345600 + i;
      data.result.r[i] = i >= 4 && i <= 11 ? data.start.r[i] : 0x87654300 + i;
    }
  for (int i = 0; i < 16; ++i)
    {
      data.start.d[i] = 0x1234567800000000 + i;
      data.result.d[i] = i >= 8 ? data.start.d[i] : 0x8765432100000000 + i;
    }

  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      memset (&data.inner, 0, sizeof (data.inner));
      memset (&data.end, 0, sizeof (data.end));
      memset (data.inner_args, 0, sizeof (data.inner_args));
      memset (data.below, 0, sizeof (data.below));
      test (&data, 1000000, 0x3333, 0x4444);

      /* The function gets all registers of its caller except for r7.  */
      check (&data.start, &data.inner, 0, 6, 0, 15);
      check (&data.start, &data.inner, 8, 12, 0, 0);
      if (data.inner.sp == data.start.sp || data.inner.sp % 8 != 0
	  || data.inner_args[0] != (unsigned int) &data
	  || data.inner_args[1] != 1000000
	  || data.inner_args[2] != 0x3333 || data.inner_args[3] != 0x4444)
	abort ();

      /* A variadic function gets the address of its arguments on the old stack
	 in ip, and needs the ones in registers below them.  */
      if (memcmp (data.start.r, data.below, sizeof (data.below)) != 0)
	abort ();

      check (&data.result, &data.end, 0, 11, 0, 15);
      if (data.end.sp != data.start.sp)
	abort ();
    }
  return 0;
}
