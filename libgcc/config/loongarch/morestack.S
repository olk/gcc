/* Support for -fsplit-stack on LoongArch.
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

/* 32-bit code does not support split stacks.  */
#ifdef __loongarch_lp64

/* Excess space needed to call ld.so resolver for lazy plt resolution, and for
   the C++ runtime, which has no split stacks: a function can throw an
   exception close to the end of its stack, and no linker gives it more.
   Rethrowing an exception needs the most, about 6000 bytes.  This also
   includes the 256 bytes that a small function may use without a check
   (SPLIT_STACK_AVAILABLE in loongarch.cc).  */
#define BACKOFF		7168

/* The offset of the stack limit from the thread pointer.  This is
   tcbhead_t.private of glibc, which glibc does not use.  */
#define STACK_LIMIT	-8

/* The frame of __morestack on the old stack.  The offsets are relative to $fp.
   The argument registers must lie directly below the arguments on the stack,
   because va_arg reads both.  So this looks like the frame of a variadic
   function.  __splitstack_find knows the size.  */
#define ARG_REGS	0	/* $a0 to $a7 */
#define ARG_SPACE	64
#define SAVED_RA	-8
#define SAVED_FP	-16
#define ENTRY		-24	/* $t6 */
#define OTHER_REGS	-40	/* $t7, $t8 */
#define NEW_SIZE	-48
#define ARG_SIZE	-56
#define FP_REGS		-120	/* $fa0 to $fa7 */
#define LOCAL_SPACE	128
#define FRAME_SIZE	192	/* ARG_SPACE + LOCAL_SPACE */

/* Save or restore the registers for arguments and results.  Vectors are passed
   in the general registers.  */
.macro	arg_regs insn
	\insn	$a0, $fp, ARG_REGS
	\insn	$a1, $fp, ARG_REGS + 8
	\insn	$a2, $fp, ARG_REGS + 16
	\insn	$a3, $fp, ARG_REGS + 24
	\insn	$a4, $fp, ARG_REGS + 32
	\insn	$a5, $fp, ARG_REGS + 40
	\insn	$a6, $fp, ARG_REGS + 48
	\insn	$a7, $fp, ARG_REGS + 56
.endm

#if __loongarch_frlen == 64
# define FST		fst.d
# define FLD		fld.d
#else
# define FST		fst.s
# define FLD		fld.s
#endif

.macro	fp_regs insn
#ifndef __loongarch_soft_float
	\insn	$fa0, $fp, FP_REGS
	\insn	$fa1, $fp, FP_REGS + 8
	\insn	$fa2, $fp, FP_REGS + 16
	\insn	$fa3, $fp, FP_REGS + 24
	\insn	$fa4, $fp, FP_REGS + 32
	\insn	$fa5, $fp, FP_REGS + 40
	\insn	$fa6, $fp, FP_REGS + 48
	\insn	$fa7, $fp, FP_REGS + 56
#endif
.endm

/* Set the stack limit to $a0 - $a1 + BACKOFF: $a0 is the stack pointer, and $a1
   is the size of the stack below it.  The label is for the store.  */
.macro	set_limit label
	sub.d	$a0, $a0, $a1
	li.d	$a1, BACKOFF
	add.d	$a0, $a0, $a1
\label:	st.d	$a0, $tp, STACK_LIMIT
.endm

	.text
	.p2align 4

/* A function jumps to __morestack at its start if there is not enough stack:

	li.d	$t4, -<size of the frame>
	add.d	$t4, $sp, $t4
	ld.d	$t0, $tp, -8
	bgeu	$t4, $t0, .Lenough
	li.d	$t5, <size of the arguments on the stack>
	pcaddi	$t6, 2
	b	__morestack
   .Lenough:

   __morestack copies the arguments to a new stack segment, calls the address
   in $t6, and returns to the caller of the function when this call returns.
   The jump leaves the return address in $ra.  A variadic function has the
   address of its arguments on the old stack in $t7.

   This preserves $a0 to $a7, $t7, $t8 (the static chain) and $fa0 to $fa7.  */

	.globl	__morestack
	.hidden	__morestack
	.type	__morestack, @function
__morestack:
.LFB1:
	.cfi_startproc
	/* If an exception leaves this frame, a cleanup restores the stack
	   limit.  */
	.cfi_personality 0x9b, DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b, .LLSDA1
	addi.d	$sp, $sp, -FRAME_SIZE
	.cfi_def_cfa_offset FRAME_SIZE
	st.d	$ra, $sp, LOCAL_SPACE + SAVED_RA
	st.d	$fp, $sp, LOCAL_SPACE + SAVED_FP
	.cfi_offset 1, SAVED_RA - ARG_SPACE
	.cfi_offset 22, SAVED_FP - ARG_SPACE
	addi.d	$fp, $sp, LOCAL_SPACE
	.cfi_def_cfa 22, ARG_SPACE

	arg_regs st.d
	fp_regs FST
	st.d	$t6, $fp, ENTRY
	st.d	$t7, $fp, OTHER_REGS
	st.d	$t8, $fp, OTHER_REGS + 8

	/* The size of the frame that the function needs, and BACKOFF.  */
	addi.d	$t0, $fp, ARG_SPACE
	sub.d	$t0, $t0, $t4
	li.d	$t1, BACKOFF
	add.d	$t0, $t0, $t1
	st.d	$t0, $fp, NEW_SIZE
	st.d	$t5, $fp, ARG_SIZE

	/* void __morestack_block_signals (void)  */
	bl	__morestack_block_signals

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	addi.d	$a0, $fp, NEW_SIZE
	addi.d	$a1, $fp, ARG_SPACE
	ld.d	$a2, $fp, ARG_SIZE
	bl	__generic_morestack

	/* Use the new stack.  It starts with the copied arguments.  */
	move	$sp, $a0
	ld.d	$a1, $fp, NEW_SIZE
	set_limit .LEHB0

	/* void __morestack_unblock_signals (void)  */
	bl	__morestack_unblock_signals

	/* Continue the function on the new stack.  */
	arg_regs ld.d
	fp_regs FLD
	ld.d	$t6, $fp, ENTRY
	ld.d	$t7, $fp, OTHER_REGS
	ld.d	$t8, $fp, OTHER_REGS + 8
	jirl	$ra, $t6, 0

	/* Save the result.  */
	arg_regs st.d
	fp_regs FST

	bl	__morestack_block_signals

	/* void *__generic_releasestack (size_t *pavailable)  */
	addi.d	$a0, $fp, NEW_SIZE
	bl	__generic_releasestack
	ld.d	$a1, $fp, NEW_SIZE
	set_limit .LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	addi.d	$sp, $fp, -LOCAL_SPACE
	bl	__morestack_unblock_signals

	arg_regs ld.d
	fp_regs FLD
	.cfi_remember_state
	ld.d	$ra, $fp, SAVED_RA
	ld.d	$fp, $fp, SAVED_FP
	.cfi_restore 1
	.cfi_restore 22
	.cfi_def_cfa 3, FRAME_SIZE
	addi.d	$sp, $sp, FRAME_SIZE
	.cfi_def_cfa_offset 0
	jr	$ra

	/* The unwinder calls this cleanup if an exception leaves the code
	   between .LEHB0 and .LEHE0.  */
.L1:
	.cfi_restore_state
	st.d	$a0, $fp, ARG_REGS	/* The exception.  */
	bl	__morestack_block_signals

	/* size_t __generic_findstack (void *stack)  */
	move	$a0, $fp
	bl	__generic_findstack
	move	$a1, $a0
	move	$a0, $fp
	set_limit .L2

	/* Use the old stack again, as above.  The unwinder can call functions
	   that need a new segment.  */
	addi.d	$sp, $fp, -LOCAL_SPACE
	bl	__morestack_unblock_signals

	/* This function can be too far away for a BL instruction.  */
	la.global $t0, _Unwind_Resume
	ld.d	$a0, $fp, ARG_REGS
	jirl	$ra, $t0, 0
	.cfi_endproc
	.size	__morestack, .-__morestack

/* The exception table with the cleanup.  */

	.section .gcc_except_table, "a", @progbits
	.p2align 2
.LLSDA1:
	.byte	0xff			/* @LPStart format (omit)  */
	.byte	0xff			/* @TType format (omit)  */
	.byte	0x1			/* call-site format (uleb128)  */
	.uleb128 .LLSDACSE1 - .LLSDACSB1
.LLSDACSB1:
	.uleb128 .LEHB0 - .LFB1		/* start of the region  */
	.uleb128 .LEHE0 - .LEHB0	/* length  */
	.uleb128 .L1 - .LFB1		/* landing pad  */
	.uleb128 0			/* action: a cleanup  */
.LLSDACSE1:

	.hidden	DW.ref.__gcc_personality_v0
	.weak	DW.ref.__gcc_personality_v0
	.section .data.DW.ref.__gcc_personality_v0, "awG", @progbits, DW.ref.__gcc_personality_v0, comdat
	.p2align 3
	.type	DW.ref.__gcc_personality_v0, @object
DW.ref.__gcc_personality_v0:
	.dword	__gcc_personality_v0
	.size	DW.ref.__gcc_personality_v0, .-DW.ref.__gcc_personality_v0

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	.text
	.p2align 4
	.globl	__stack_split_initialize
	.hidden	__stack_split_initialize
	.type	__stack_split_initialize, @function
__stack_split_initialize:
	.cfi_startproc
	li.d	$a1, 0x4000
	sub.d	$a0, $sp, $a1
	st.d	$a0, $tp, STACK_LIMIT
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
	move	$a0, $sp
	b	__generic_morestack_set_initial_sp
	.cfi_endproc
	.size	__stack_split_initialize, .-__stack_split_initialize

/* void *__morestack_get_guard (void) returns the stack limit.  */

	.p2align 4
	.globl	__morestack_get_guard
	.hidden	__morestack_get_guard
	.type	__morestack_get_guard, @function
__morestack_get_guard:
	.cfi_startproc
	ld.d	$a0, $tp, STACK_LIMIT
	jr	$ra
	.cfi_endproc
	.size	__morestack_get_guard, .-__morestack_get_guard

/* void __morestack_set_guard (void *) sets the stack limit.  */

	.p2align 4
	.globl	__morestack_set_guard
	.hidden	__morestack_set_guard
	.type	__morestack_set_guard, @function
__morestack_set_guard:
	.cfi_startproc
	st.d	$a0, $tp, STACK_LIMIT
	jr	$ra
	.cfi_endproc
	.size	__morestack_set_guard, .-__morestack_set_guard

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	.p2align 4
	.globl	__morestack_make_guard
	.hidden	__morestack_make_guard
	.type	__morestack_make_guard, @function
__morestack_make_guard:
	.cfi_startproc
	sub.d	$a0, $a0, $a1
	li.d	$a1, BACKOFF
	add.d	$a0, $a0, $a1
	jr	$ra
	.cfi_endproc
	.size	__morestack_make_guard, .-__morestack_make_guard

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", @init_array
	.p2align 3
	.dword	__stack_split_initialize
	.dword	__morestack_load_mmap

	.section .note.GNU-split-stack, "", @progbits
	.section .note.GNU-no-split-stack, "", @progbits

#endif /* __loongarch_lp64 */

	.section .note.GNU-stack, "", @progbits
