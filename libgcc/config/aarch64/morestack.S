/* Support for -fsplit-stack on AArch64.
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

#include "aarch64-asm.h"

/* ILP32 does not support split stacks.  */
#ifdef __LP64__

/* Excess space needed to call ld.so resolver for lazy plt resolution, and for
   the C++ runtime, which has no split stacks: a function can throw an
   exception close to the end of its stack, and no linker gives it more.
   Rethrowing an exception needs the most, about 7500 bytes.  This also
   includes the 256 bytes that a small function may use without a check
   (SPLIT_STACK_AVAILABLE in aarch64.cc).  */
#define BACKOFF		9216

/* The offset of the stack limit from the thread pointer.  This is
   tcbhead_t.private of glibc, which glibc does not use.  */
#define STACK_LIMIT	8

/* The frame of __morestack on the old stack.  The offsets are relative to x29,
   which points to the frame record.  __splitstack_find knows the size.  */
#define ARG_REGS	16	/* x0 to x9 */
#define OTHER_REGS	96	/* x12, x15, x18 */
#define NEW_SIZE	120
#define ARG_SIZE	128
#define VEC_REGS	144	/* q0 to q23 */
#define FRAME_SIZE	528

#ifdef __ARM_FEATURE_BTI_DEFAULT
# define BTI_J		hint	36
#else
# define BTI_J
#endif

/* Save or restore the vector registers.  Apart from those for arguments and
   results, this includes the registers that functions with the vector PCS have
   to preserve.  The functions in C that we call could change them.  */
.macro	vec_regs insn
	\insn	q0, q1, [x29, VEC_REGS]
	\insn	q2, q3, [x29, VEC_REGS + 32]
	\insn	q4, q5, [x29, VEC_REGS + 64]
	\insn	q6, q7, [x29, VEC_REGS + 96]
	\insn	q8, q9, [x29, VEC_REGS + 128]
	\insn	q10, q11, [x29, VEC_REGS + 160]
	\insn	q12, q13, [x29, VEC_REGS + 192]
	\insn	q14, q15, [x29, VEC_REGS + 224]
	\insn	q16, q17, [x29, VEC_REGS + 256]
	\insn	q18, q19, [x29, VEC_REGS + 288]
	\insn	q20, q21, [x29, VEC_REGS + 320]
	\insn	q22, q23, [x29, VEC_REGS + 352]
.endm

/* Set the stack limit to x0 - x1 + BACKOFF: x0 is the stack pointer, and x1 is
   the size of the stack below it.  The label is for the store.  */
.macro	set_limit label
	sub	x0, x0, x1
	mov	x1, BACKOFF
	add	x0, x0, x1
	mrs	x1, tpidr_el0
\label:	str	x0, [x1, STACK_LIMIT]
.endm

	.text
	.p2align 4

/* A function jumps to __morestack at its start if there is not enough stack:

	mrs	x16, tpidr_el0
	ldr	x16, [x16, 8]
	sub	x10, sp, <size of the frame>
	cmp	x10, x16
	b.hs	.Lenough
	mov	x11, <size of the arguments on the stack>
	adr	x12, .+8
	b	__morestack
	bti	c			(with branch protection)
   .Lenough:

   __morestack copies the arguments to a new stack segment, calls the address
   in x12, and returns to the caller of the function when this call returns.
   The jump leaves the return address in x30, which is also correct with a
   guarded control stack.  A variadic function has the address of its arguments
   on the old stack in x9.

   This preserves x0 to x9, x15 (used by -mtrack-speculation), x18 (the static
   chain) and q0 to q23.  */

	.global	__morestack
	HIDDEN (__morestack)
	SYMBOL_TYPE (__morestack, %function)
__morestack:
.LFB1:
	.cfi_startproc
	/* If an exception leaves this frame, a cleanup restores the stack
	   limit.  */
	.cfi_personality 0x9b, DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b, .LLSDA1
	/* The linker can let the jump go through a veneer.  */
	BTI_C
	PACIASP
	sub	sp, sp, FRAME_SIZE
	.cfi_def_cfa_offset FRAME_SIZE
	stp	x29, x30, [sp]
	.cfi_offset 29, -FRAME_SIZE
	.cfi_offset 30, -FRAME_SIZE + 8
	mov	x29, sp
	.cfi_def_cfa_register 29

	stp	x0, x1, [x29, ARG_REGS]
	stp	x2, x3, [x29, ARG_REGS + 16]
	stp	x4, x5, [x29, ARG_REGS + 32]
	stp	x6, x7, [x29, ARG_REGS + 48]
	stp	x8, x9, [x29, ARG_REGS + 64]
	stp	x12, x15, [x29, OTHER_REGS]
	str	x18, [x29, OTHER_REGS + 16]
	vec_regs stp

	/* The size of the frame that the function needs, and BACKOFF.  */
	add	x0, x29, FRAME_SIZE
	sub	x0, x0, x10
	mov	x1, BACKOFF
	add	x0, x0, x1
	str	x0, [x29, NEW_SIZE]
	str	x11, [x29, ARG_SIZE]

	/* void __morestack_block_signals (void)  */
	bl	__morestack_block_signals

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	add	x0, x29, NEW_SIZE
	add	x1, x29, FRAME_SIZE
	ldr	x2, [x29, ARG_SIZE]
	bl	__generic_morestack

	/* Use the new stack.  It starts with the copied arguments.  */
	mov	sp, x0
	ldr	x1, [x29, NEW_SIZE]
	set_limit .LEHB0

	/* void __morestack_unblock_signals (void)  */
	bl	__morestack_unblock_signals

	/* Continue the function on the new stack.  */
	vec_regs ldp
	ldr	x18, [x29, OTHER_REGS + 16]
	ldp	x12, x15, [x29, OTHER_REGS]
	ldp	x8, x9, [x29, ARG_REGS + 64]
	ldp	x6, x7, [x29, ARG_REGS + 48]
	ldp	x4, x5, [x29, ARG_REGS + 32]
	ldp	x2, x3, [x29, ARG_REGS + 16]
	ldp	x0, x1, [x29, ARG_REGS]
	blr	x12

	/* Save the result.  */
	stp	x0, x1, [x29, ARG_REGS]
	vec_regs stp

	bl	__morestack_block_signals

	/* void *__generic_releasestack (size_t *pavailable)  */
	add	x0, x29, NEW_SIZE
	bl	__generic_releasestack
	ldr	x1, [x29, NEW_SIZE]
	set_limit .LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	mov	sp, x29
	bl	__morestack_unblock_signals

	vec_regs ldp
	ldp	x0, x1, [x29, ARG_REGS]
	.cfi_remember_state
	ldp	x29, x30, [sp]
	.cfi_restore 29
	.cfi_restore 30
	.cfi_def_cfa 31, FRAME_SIZE
	add	sp, sp, FRAME_SIZE
	.cfi_def_cfa_offset 0
	AUTIASP
	ret

	/* The unwinder calls this cleanup if an exception leaves the code
	   between .LEHB0 and .LEHE0.  */
.L1:
	.cfi_restore_state
	BTI_J
	str	x0, [x29, ARG_REGS]	/* The exception.  */
	bl	__morestack_block_signals

	/* size_t __generic_findstack (void *stack)  */
	mov	x0, x29
	bl	__generic_findstack
	mov	x1, x0
	mov	x0, x29
	set_limit .L2

	/* Continue on the old stack.  The next function that needs a new
	   stack segment gets the one that we have just left, while the
	   unwinder still runs.  */
	mov	sp, x29
	bl	__morestack_unblock_signals

	ldr	x0, [x29, ARG_REGS]
	bl	_Unwind_Resume
	.cfi_endproc
	SYMBOL_SIZE (__morestack)

/* The exception table with the cleanup.  */

	.section .gcc_except_table, "a", %progbits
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
	.section .data.DW.ref.__gcc_personality_v0, "awG", %progbits, DW.ref.__gcc_personality_v0, comdat
	.p2align 3
	SYMBOL_TYPE (DW.ref.__gcc_personality_v0, %object)
DW.ref.__gcc_personality_v0:
	.xword	__gcc_personality_v0
	SYMBOL_SIZE (DW.ref.__gcc_personality_v0)

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	.text
	.p2align 4
	.global	__stack_split_initialize
	HIDDEN (__stack_split_initialize)
	SYMBOL_TYPE (__stack_split_initialize, %function)
__stack_split_initialize:
	.cfi_startproc
	BTI_C
	sub	x0, sp, 0x4000
	mrs	x1, tpidr_el0
	str	x0, [x1, STACK_LIMIT]
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
	mov	x0, sp
	mov	x1, 0x4000
	b	__generic_morestack_set_initial_sp
	.cfi_endproc
	SYMBOL_SIZE (__stack_split_initialize)

/* void *__morestack_get_guard (void) returns the stack limit.  */

	.p2align 4
	.global	__morestack_get_guard
	HIDDEN (__morestack_get_guard)
	SYMBOL_TYPE (__morestack_get_guard, %function)
__morestack_get_guard:
	.cfi_startproc
	BTI_C
	mrs	x0, tpidr_el0
	ldr	x0, [x0, STACK_LIMIT]
	ret
	.cfi_endproc
	SYMBOL_SIZE (__morestack_get_guard)

/* void __morestack_set_guard (void *) sets the stack limit.  */

	.p2align 4
	.global	__morestack_set_guard
	HIDDEN (__morestack_set_guard)
	SYMBOL_TYPE (__morestack_set_guard, %function)
__morestack_set_guard:
	.cfi_startproc
	BTI_C
	mrs	x1, tpidr_el0
	str	x0, [x1, STACK_LIMIT]
	ret
	.cfi_endproc
	SYMBOL_SIZE (__morestack_set_guard)

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	.p2align 4
	.global	__morestack_make_guard
	HIDDEN (__morestack_make_guard)
	SYMBOL_TYPE (__morestack_make_guard, %function)
__morestack_make_guard:
	.cfi_startproc
	BTI_C
	sub	x0, x0, x1
	mov	x1, BACKOFF
	add	x0, x0, x1
	ret
	.cfi_endproc
	SYMBOL_SIZE (__morestack_make_guard)

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", %init_array
	.p2align 3
	.xword	__stack_split_initialize
	.xword	__morestack_load_mmap

	.section .note.GNU-split-stack, "", %progbits
	.section .note.GNU-no-split-stack, "", %progbits

#endif /* __LP64__ */
