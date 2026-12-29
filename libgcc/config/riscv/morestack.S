/* Support for -fsplit-stack on RISC-V.
   Copyright (C) 2026 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 3, or (at your option) any later
version.

GCC is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

Under Section 7 of GPL version 3, you are granted additional
permissions described in the GCC Runtime Library Exception, version
3.1, as published by the Free Software Foundation.

You should have received a copy of the GNU General Public License and
a copy of the GCC Runtime Library Exception along with this program;
see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
<http://www.gnu.org/licenses/>.  */

#include "riscv-asm.h"

/* The ABIs for RV32E and RV64E do not support split stacks.  */
#if !defined __riscv_32e && !defined __riscv_64e

/* BACKOFF is the excess space needed to call ld.so resolver for lazy plt
   resolution, and for the C++ runtime, which has no split stacks: a function
   can throw an exception close to the end of its stack, and no linker gives it
   more.  Rethrowing an exception needs the most, about 9600 bytes in 64-bit
   code and 5400 bytes in 32-bit code.  This also includes the 256 bytes that a
   small function may use without a check (SPLIT_STACK_AVAILABLE in
   riscv.cc).  */
#if __riscv_xlen == 64
#define BACKOFF		11520
#define WORD		8
#define REG_S		sd
#define REG_L		ld
#define POINTER		.8byte
#else
#define BACKOFF		6656
#define WORD		4
#define REG_S		sw
#define REG_L		lw
#define POINTER		.4byte
#endif

#ifdef __riscv_float_abi_single
#define FREG_S		fsw
#define FREG_L		flw
#else
#define FREG_S		fsd
#define FREG_L		fld
#endif

/* The offset of the stack limit from the thread pointer.  This is
   tcbhead_t.private of glibc, which glibc does not use.  */
#define STACK_LIMIT	-WORD

/* The frame of __morestack on the old stack.  The offsets are relative to s0,
   which points to the saved argument registers a0 to a7.  They are directly
   below the arguments on the stack, because va_arg of a variadic function
   expects them there.  __splitstack_find knows the size.  */
#define ARGS		8*WORD		/* sp in the function  */
#define SAVED_RA	-1*WORD
#define SAVED_S0	-2*WORD
#define SAVED_T0	-3*WORD
#define SAVED_T2	-4*WORD
#define SAVED_T3	-5*WORD
#define SAVED_T4	-6*WORD
#define NEW_SIZE	-7*WORD
#define ARG_SIZE	-8*WORD
#define FP_REGS		(-8*WORD-64)	/* fa0 to fa7 */
#define FRAME_SIZE	(16*WORD+64)

/* Save or restore the argument registers.  */
.macro	arg_regs insn
	\insn	a0, 0*WORD(s0)
	\insn	a1, 1*WORD(s0)
	\insn	a2, 2*WORD(s0)
	\insn	a3, 3*WORD(s0)
	\insn	a4, 4*WORD(s0)
	\insn	a5, 5*WORD(s0)
	\insn	a6, 6*WORD(s0)
	\insn	a7, 7*WORD(s0)
.endm

.macro	fp_arg_regs insn
#ifndef __riscv_float_abi_soft
	\insn	fa0, FP_REGS+0(s0)
	\insn	fa1, FP_REGS+8(s0)
	\insn	fa2, FP_REGS+16(s0)
	\insn	fa3, FP_REGS+24(s0)
	\insn	fa4, FP_REGS+32(s0)
	\insn	fa5, FP_REGS+40(s0)
	\insn	fa6, FP_REGS+48(s0)
	\insn	fa7, FP_REGS+56(s0)
#endif
.endm

/* Save or restore the registers for the result.  */
.macro	result_regs insn, fp_insn
	\insn	a0, 0*WORD(s0)
	\insn	a1, 1*WORD(s0)
#ifndef __riscv_float_abi_soft
	\fp_insn	fa0, FP_REGS+0(s0)
	\fp_insn	fa1, FP_REGS+8(s0)
#endif
.endm

/* Set the stack limit to a0 - a1 + BACKOFF: a0 is the stack pointer, and a1 is
   the size of the stack below it.  The label is for the store.  */
.macro	set_limit label
	sub	a0, a0, a1
	li	a1, BACKOFF
	add	a0, a0, a1
\label:	REG_S	a0, STACK_LIMIT(tp)
.endm

	.text
	.p2align 4

/* A function calls __morestack at its start if there is not enough stack:

	ld	t1, -8(tp)
	addi	t5, sp, -<size of the frame>
	bgeu	t5, t1, .Lenough
	li	t6, <size of the arguments on the stack>
	call	t0, __morestack
   .Lenough:

   __morestack copies the arguments to a new stack segment, calls the address
   in t0, and returns to the caller of the function when this call returns.
   The first call leaves the return address of the function in ra.  A jump to
   an address in t0 needs no landing pad.  A variadic function has the address
   of its arguments on the old stack in t4.

   This preserves a0 to a7, fa0 to fa7, t2 and t3 (one of them is the static
   chain) and t4.  It does not preserve the vector registers.  */

	.globl	__morestack
	.hidden	__morestack
	FUNC_TYPE (__morestack)
__morestack:
.LFB1:
	.cfi_startproc
	/* If an exception leaves this frame, a cleanup restores the stack
	   limit.  */
	.cfi_personality 0x9b, DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b, .LLSDA1
	LPAD
#ifdef __riscv_zicfiss
	/* The unwinder expects one entry on the shadow stack for each
	   frame.  */
	sspush	ra
#endif
	addi	sp, sp, -FRAME_SIZE
	.cfi_def_cfa_offset FRAME_SIZE
	REG_S	s0, FRAME_SIZE-ARGS+SAVED_S0(sp)
	.cfi_offset 8, SAVED_S0-ARGS
	REG_S	ra, FRAME_SIZE-ARGS+SAVED_RA(sp)
	.cfi_offset 1, SAVED_RA-ARGS
	addi	s0, sp, FRAME_SIZE-ARGS
	.cfi_def_cfa 8, ARGS

	arg_regs REG_S
	fp_arg_regs FREG_S
	REG_S	t0, SAVED_T0(s0)
	REG_S	t2, SAVED_T2(s0)
	REG_S	t3, SAVED_T3(s0)
	REG_S	t4, SAVED_T4(s0)

	/* The size of the frame that the function needs, and BACKOFF.  */
	addi	a0, s0, ARGS
	sub	a0, a0, t5
	li	a1, BACKOFF
	add	a0, a0, a1
	REG_S	a0, NEW_SIZE(s0)
	REG_S	t6, ARG_SIZE(s0)

	/* void __morestack_block_signals (void)  */
	call	__morestack_block_signals

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	addi	a0, s0, NEW_SIZE
	addi	a1, s0, ARGS
	REG_L	a2, ARG_SIZE(s0)
	call	__generic_morestack

	/* Use the new stack.  It starts with the copied arguments.  */
	mv	sp, a0
	REG_L	a1, NEW_SIZE(s0)
	set_limit .LEHB0

	/* void __morestack_unblock_signals (void)  */
	call	__morestack_unblock_signals

	/* Continue the function on the new stack.  */
	REG_L	t4, SAVED_T4(s0)
	REG_L	t3, SAVED_T3(s0)
	REG_L	t2, SAVED_T2(s0)
	REG_L	t0, SAVED_T0(s0)
	fp_arg_regs FREG_L
	arg_regs REG_L
	jalr	ra, t0

	/* Save the result.  */
	result_regs REG_S, FREG_S

	call	__morestack_block_signals

	/* void *__generic_releasestack (size_t *pavailable)  */
	addi	a0, s0, NEW_SIZE
	call	__generic_releasestack
	REG_L	a1, NEW_SIZE(s0)
	set_limit .LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	addi	sp, s0, ARGS-FRAME_SIZE
	call	__morestack_unblock_signals

	result_regs REG_L, FREG_L
	.cfi_remember_state
	REG_L	ra, SAVED_RA(s0)
	.cfi_restore 1
	REG_L	s0, SAVED_S0(s0)
	.cfi_restore 8
	.cfi_def_cfa 2, FRAME_SIZE
	addi	sp, sp, FRAME_SIZE
	.cfi_def_cfa_offset 0
#ifdef __riscv_zicfiss
	sspopchk ra
#endif
	ret

	/* The unwinder calls this cleanup if an exception leaves the code
	   between .LEHB0 and .LEHE0.  It jumps through ra, which needs no
	   landing pad.  */
.L1:
	.cfi_restore_state
	REG_S	a0, 0(s0)		/* The exception.  */

	call	__morestack_block_signals

	/* size_t __generic_findstack (void *stack)  */
	mv	a0, s0
	call	__generic_findstack
	mv	a1, a0
	mv	a0, s0
	set_limit .L2

	/* Use the old stack again, for the same reason as above.  The functions
	   that _Unwind_Resume calls can also need a new segment.  */
	addi	sp, s0, ARGS-FRAME_SIZE
	call	__morestack_unblock_signals

	REG_L	a0, 0(s0)
	call	_Unwind_Resume
	.cfi_endproc
	FUNC_SIZE (__morestack)

/* The exception table with the cleanup.  The linker can change the distance of
   two labels in the code, which not all assemblers support for LEB128.  */

	.section .gcc_except_table, "a", @progbits
	.p2align 2
.LLSDA1:
	.byte	0xff			/* @LPStart format (omit)  */
	.byte	0xff			/* @TType format (omit)  */
	.byte	0x3			/* call-site format (udata4)  */
	.uleb128 .LLSDACSE1 - .LLSDACSB1
.LLSDACSB1:
	.4byte	.LEHB0 - .LFB1		/* start of the region  */
	.4byte	.LEHE0 - .LEHB0		/* length  */
	.4byte	.L1 - .LFB1		/* landing pad  */
	.uleb128 0			/* action: a cleanup  */
.LLSDACSE1:

	.hidden	DW.ref.__gcc_personality_v0
	.weak	DW.ref.__gcc_personality_v0
	.section .data.DW.ref.__gcc_personality_v0, "awG", @progbits, DW.ref.__gcc_personality_v0, comdat
	.balign	WORD
	.type	DW.ref.__gcc_personality_v0, @object
DW.ref.__gcc_personality_v0:
	POINTER	__gcc_personality_v0
	.size	DW.ref.__gcc_personality_v0, WORD

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	.text
	.hidden	__stack_split_initialize
FUNC_BEGIN (__stack_split_initialize)
	.cfi_startproc
	li	a1, 0x4000
	sub	a0, sp, a1
	REG_S	a0, STACK_LIMIT(tp)
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
	mv	a0, sp
	tail	__generic_morestack_set_initial_sp
	.cfi_endproc
FUNC_END (__stack_split_initialize)

/* void *__morestack_get_guard (void) returns the stack limit.  */

	.hidden	__morestack_get_guard
FUNC_BEGIN (__morestack_get_guard)
	.cfi_startproc
	REG_L	a0, STACK_LIMIT(tp)
	ret
	.cfi_endproc
FUNC_END (__morestack_get_guard)

/* void __morestack_set_guard (void *) sets the stack limit.  */

	.hidden	__morestack_set_guard
FUNC_BEGIN (__morestack_set_guard)
	.cfi_startproc
	REG_S	a0, STACK_LIMIT(tp)
	ret
	.cfi_endproc
FUNC_END (__morestack_set_guard)

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	.hidden	__morestack_make_guard
FUNC_BEGIN (__morestack_make_guard)
	.cfi_startproc
	sub	a0, a0, a1
	li	a1, BACKOFF
	add	a0, a0, a1
	ret
	.cfi_endproc
FUNC_END (__morestack_make_guard)

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", @init_array
	.balign	WORD
	POINTER	__stack_split_initialize
	POINTER	__morestack_load_mmap

	.section .note.GNU-split-stack, "", @progbits
	.section .note.GNU-no-split-stack, "", @progbits

#endif /* !__riscv_32e && !__riscv_64e */

	.section .note.GNU-stack, "", @progbits
