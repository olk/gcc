/* Check which registers __morestack preserves, that it copies the arguments on
   the stack, and that it returns to the caller of the function.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct regs
{
  unsigned long o[6];
  unsigned long sp;
  unsigned long g3;
  unsigned long g5;
  unsigned long gsr;
  unsigned long f[16];		/* %f0 to %f30 */
};

struct data
{
  /* The registers when the function starts, when it continues on the new
     segment, when it returns, and when its caller continues.  */
  struct regs start, inner, result, end;
  unsigned long args[4];
  unsigned long inner_args[4];
  unsigned long frame_size;
  /* The registers %l1 to %l7 and %i0 to %i5 of the caller.  */
  unsigned long window[13];
  unsigned long end_window[13];
} data;

/* The code below knows these offsets.  */
_Static_assert (offsetof (struct data, inner) == 208, "inner");
_Static_assert (offsetof (struct data, result) == 416, "result");
_Static_assert (offsetof (struct data, end) == 624, "end");
_Static_assert (offsetof (struct data, args) == 832, "args");
_Static_assert (offsetof (struct data, inner_args) == 864, "inner_args");
_Static_assert (offsetof (struct data, frame_size) == 896, "frame_size");
_Static_assert (offsetof (struct data, window) == 904, "window");
_Static_assert (offsetof (struct data, end_window) == 1008, "end_window");

#ifdef __VIS__
# define LOAD_GSR							\
  "	ldx	[%g1 + 72], %g4\n"					\
  "	wr	%g4, 0, %gsr\n"
# define STORE_GSR							\
  "	rd	%gsr, %g4\n"						\
  "	stx	%g4, [%g1 + 72]\n"
#else
# define LOAD_GSR
# define STORE_GSR
#endif

/* Load or store the registers at %g1.  %g2 always contains the address of the
   data, and %g4 is a scratch register.  */
#define LOAD								\
  LOAD_GSR								\
  "	ldd	[%g1 + 80], %f0\n"					\
  "	ldd	[%g1 + 88], %f2\n"					\
  "	ldd	[%g1 + 96], %f4\n"					\
  "	ldd	[%g1 + 104], %f6\n"					\
  "	ldd	[%g1 + 112], %f8\n"					\
  "	ldd	[%g1 + 120], %f10\n"					\
  "	ldd	[%g1 + 128], %f12\n"					\
  "	ldd	[%g1 + 136], %f14\n"					\
  "	ldd	[%g1 + 144], %f16\n"					\
  "	ldd	[%g1 + 152], %f18\n"					\
  "	ldd	[%g1 + 160], %f20\n"					\
  "	ldd	[%g1 + 168], %f22\n"					\
  "	ldd	[%g1 + 176], %f24\n"					\
  "	ldd	[%g1 + 184], %f26\n"					\
  "	ldd	[%g1 + 192], %f28\n"					\
  "	ldd	[%g1 + 200], %f30\n"					\
  "	ldx	[%g1 + 56], %g3\n"					\
  "	ldx	[%g1 + 64], %g5\n"					\
  "	ldx	[%g1], %o0\n"						\
  "	ldx	[%g1 + 8], %o1\n"					\
  "	ldx	[%g1 + 16], %o2\n"					\
  "	ldx	[%g1 + 24], %o3\n"					\
  "	ldx	[%g1 + 32], %o4\n"					\
  "	ldx	[%g1 + 40], %o5\n"
#define STORE								\
  STORE_GSR								\
  "	std	%f0, [%g1 + 80]\n"					\
  "	std	%f2, [%g1 + 88]\n"					\
  "	std	%f4, [%g1 + 96]\n"					\
  "	std	%f6, [%g1 + 104]\n"					\
  "	std	%f8, [%g1 + 112]\n"					\
  "	std	%f10, [%g1 + 120]\n"					\
  "	std	%f12, [%g1 + 128]\n"					\
  "	std	%f14, [%g1 + 136]\n"					\
  "	std	%f16, [%g1 + 144]\n"					\
  "	std	%f18, [%g1 + 152]\n"					\
  "	std	%f20, [%g1 + 160]\n"					\
  "	std	%f22, [%g1 + 168]\n"					\
  "	std	%f24, [%g1 + 176]\n"					\
  "	std	%f26, [%g1 + 184]\n"					\
  "	std	%f28, [%g1 + 192]\n"					\
  "	std	%f30, [%g1 + 200]\n"					\
  "	stx	%sp, [%g1 + 48]\n"					\
  "	stx	%g3, [%g1 + 56]\n"					\
  "	stx	%g5, [%g1 + 64]\n"					\
  "	stx	%o0, [%g1]\n"						\
  "	stx	%o1, [%g1 + 8]\n"					\
  "	stx	%o2, [%g1 + 16]\n"					\
  "	stx	%o3, [%g1 + 24]\n"					\
  "	stx	%o4, [%g1 + 32]\n"					\
  "	stx	%o5, [%g1 + 40]\n"

/* Load or store the registers of the window.  */
#define WINDOW(R1, R2)							\
  "	add	%l0, 904, %g1\n"					\
  WINDOW_1 (R1, R2, "l1", 0)						\
  WINDOW_1 (R1, R2, "l2", 8)						\
  WINDOW_1 (R1, R2, "l3", 16)						\
  WINDOW_1 (R1, R2, "l4", 24)						\
  WINDOW_1 (R1, R2, "l5", 32)						\
  WINDOW_1 (R1, R2, "l6", 40)						\
  WINDOW_1 (R1, R2, "l7", 48)						\
  WINDOW_1 (R1, R2, "i0", 56)						\
  WINDOW_1 (R1, R2, "i1", 64)						\
  WINDOW_1 (R1, R2, "i2", 72)						\
  WINDOW_1 (R1, R2, "i3", 80)						\
  WINDOW_1 (R1, R2, "i4", 88)						\
  WINDOW_1 (R1, R2, "i5", 96)
#define WINDOW_1(R1, R2, REG, N) R1 (REG, N, R2)
#define LOAD_WINDOW(REG, N, BASE)					\
  "	ldx	[%g1 + " BASE #N "], %" REG "\n"
#define STORE_WINDOW(REG, N, BASE)					\
  "	stx	%" REG ", [%g1 + " BASE #N "]\n"

void test (struct data *);

asm (
"	.register	%g2, #scratch\n"
"	.register	%g3, #scratch\n"
"	.section	\".text\"\n"
"	.align	4\n"
"	.type	test, #function\n"
"test:\n"
"	save	%sp, -208, %sp\n"
"	mov	%i0, %l0\n"
"	mov	%i0, %g2\n"
/* The arguments on the stack.  */
"	ldx	[%g2 + 832], %g1\n"
"	stx	%g1, [%sp + 2047 + 176]\n"
"	ldx	[%g2 + 840], %g1\n"
"	stx	%g1, [%sp + 2047 + 184]\n"
"	ldx	[%g2 + 848], %g1\n"
"	stx	%g1, [%sp + 2047 + 192]\n"
"	ldx	[%g2 + 856], %g1\n"
"	stx	%g1, [%sp + 2047 + 200]\n"
	WINDOW (LOAD_WINDOW, "")
"	stx	%sp, [%g2 + 48]\n"
"	mov	%g2, %g1\n"
	LOAD
"	call	.Lfunction\n"
"	 nop\n"
"	add	%g2, 624, %g1\n"
	STORE
	WINDOW (STORE_WINDOW, "104 + ")
"	ret\n"
"	 restore\n"
"	.size	test, .-test\n"

/* This function always calls __morestack.  */
"	.type	.Lfunction, #function\n"
".Lfunction:\n"
"	ldx	[%g2 + 896], %g4\n"
"	sub	%sp, %g4, %g4\n"
"	stx	%o7, [%sp + 2047 + 136]\n"
"	call	__morestack\n"
"	 mov	80, %g1\n"
"	add	%g2, 208, %g1\n"
	STORE
"	ldx	[%sp + 2047 + 176], %g4\n"
"	stx	%g4, [%g2 + 864]\n"
"	ldx	[%sp + 2047 + 184], %g4\n"
"	stx	%g4, [%g2 + 872]\n"
"	ldx	[%sp + 2047 + 192], %g4\n"
"	stx	%g4, [%g2 + 880]\n"
"	ldx	[%sp + 2047 + 200], %g4\n"
"	stx	%g4, [%g2 + 888]\n"
"	add	%g2, 416, %g1\n"
	LOAD
"	jmp	%o7 + 8\n"
"	 nop\n"
"	.size	.Lfunction, .-.Lfunction\n"
);

int
main (void)
{
  /* Different bits of %gsr that all versions of the register have.  */
  data.start.gsr = 0x7d;
  data.result.gsr = 0x82;
  data.start.g3 = 0x1234567800000003;
  data.result.g3 = 0x8765432100000003;
  data.start.g5 = 0x1234567800000005;
  data.result.g5 = 0x8765432100000005;
  for (int i = 0; i < 6; ++i)
    {
      data.start.o[i] = 0x1234567800000010 + i;
      data.result.o[i] = 0x8765432100000010 + i;
    }
  for (int i = 0; i < 16; ++i)
    {
      data.start.f[i] = 0x12345678abcdef00 + i;
      data.result.f[i] = 0x87654321fedcba00 + i;
    }
  for (int i = 0; i < 4; ++i)
    data.args[i] = 0x5555555500000000 + i;
  for (int i = 0; i < 13; ++i)
    data.window[i] = 0x7777777700000000 + i;
  data.frame_size = 1000000;

  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      memset (&data.inner, 0, sizeof (data.inner));
      memset (&data.end, 0, sizeof (data.end));
      memset (data.inner_args, 0, sizeof (data.inner_args));
      memset (data.end_window, 0, sizeof (data.end_window));
      test (&data);

      /* All arguments, the static chain, and registers that can belong to the
	 application.  */
      if (memcmp (data.inner.o, data.start.o, sizeof (data.start.o)) != 0
	  || memcmp (data.inner.f, data.start.f, sizeof (data.start.f)) != 0
	  || data.inner.g3 != data.start.g3
	  || data.inner.g5 != data.start.g5)
	abort ();
      if (data.inner.sp == data.start.sp || (data.inner.sp + 2047) % 16 != 0
	  || memcmp (data.inner_args, data.args, sizeof (data.args)) != 0)
	abort ();

      /* The results.  */
      if (memcmp (data.end.o, data.result.o, 4 * sizeof (long)) != 0
	  || memcmp (data.end.f, data.result.f, 4 * sizeof (long)) != 0
	  || data.end.g3 != data.result.g3)
	abort ();
#ifdef __VIS__
      if (data.inner.gsr != data.start.gsr
	  || data.end.gsr != data.result.gsr)
	abort ();
#endif

      /* The caller has its registers back.  */
      if (data.end.sp != data.start.sp
	  || memcmp (data.end_window, data.window, sizeof (data.window)) != 0)
	abort ();
    }
  return 0;
}
