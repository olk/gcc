/* Support for -fsplit-stack on Alpha.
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

/* Excess space needed to call ld.so resolver for lazy plt resolution, and for
   the C++ runtime, which has no split stacks: a function can throw an
   exception close to the end of its stack, and no linker gives it more.  The
   first exception of a static program needs the most, about 5700 bytes.  This
   also includes the 256 bytes that a small function may use without a check
   (SPLIT_STACK_AVAILABLE in alpha.cc).  */
#define BACKOFF		7168

/* The offset of the stack limit from the thread pointer.  This is
   tcbhead_t.private of glibc, which glibc does not use.  */
#define STACK_LIMIT	8

/* The frame of __morestack on the old stack.  The offsets are relative to $15.
   A variadic function looks for the registers for arguments in the last 96
   bytes.  __splitstack_find knows the size.  */
#define FP_REG		0	/* $15 */
#define RA_REG		8	/* $26 */
#define GP_REG		16	/* $29 */
#define CHAIN_REG	24	/* $1 */
#define ARGP_REG	32	/* $8 */
#define CONTINUE	40	/* $24 */
#define NEW_SIZE	48
#define ARG_SIZE	56
#define FP_ARG_REGS	64	/* $f16 to $f21 */
#define ARG_REGS	112	/* $16 to $21 */
#define FRAME_SIZE	160

/* Load the GP of this file.  A large program can have several ones.  */
.macro	load_gp
	br	$27, 1f
1:	ldgp	$29, 0($27)
.endm

/* Call a function in C, which can change the GP.  */
.macro	call function
	jsr	$26, \function
	ldgp	$29, 0($26)
.endm

/* Set the stack limit to $0 - $1 + BACKOFF: $0 is the stack pointer, and $1 is
   the size of the stack below it.  The label is for the store.  */
.macro	set_limit label
	subq	$0, $1, $1
	lda	$1, BACKOFF($1)
	rduniq				/* $0 = the thread pointer.  */
\label:	stq	$1, STACK_LIMIT($0)
.endm

	.set	noreorder
	.set	noat

	.text
	.align	4

/* A function jumps to __morestack at its start if there is not enough stack:

	ldgp	$29, 0($27)
   $function..ng:
	lda	$22, -<size of the frame>($30)
	rduniq
	ldq	$0, 8($0)
	cmpule	$0, $22, $0
	bne	$0, $Lenough
	lda	$23, <size of the arguments on the stack>($31)
	ldq	$27, __morestack($29)
	jmp	$24, ($27), __morestack
   $Lenough:

   __morestack copies the arguments to a new stack segment, calls the address
   in $24, and returns to the caller of the function when this call returns.
   The jump leaves the return address in $26.  A variadic function has the
   address of its arguments on the old stack in $8.

   This preserves $1 (the static chain), $8, $16 to $21, $f16 to $f21 and
   $29.  */

	.globl	__morestack
	.hidden	__morestack
	.type	__morestack, @function
	.usepv	__morestack, no
__morestack:
$LFB1:
	.cfi_startproc
	/* If an exception leaves this frame, a cleanup restores the stack
	   limit.  */
	.cfi_personality 0x9b, DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b, $LLSDA1
	lda	$30, -FRAME_SIZE($30)
	.cfi_def_cfa_offset FRAME_SIZE
	stq	$15, FP_REG($30)
	stq	$26, RA_REG($30)
	.cfi_offset 15, FP_REG - FRAME_SIZE
	.cfi_offset 26, RA_REG - FRAME_SIZE
	mov	$30, $15
	.cfi_def_cfa_register 15

	stq	$29, GP_REG($15)
	stq	$1, CHAIN_REG($15)
	stq	$8, ARGP_REG($15)
	stq	$24, CONTINUE($15)
	stt	$f16, FP_ARG_REGS($15)
	stt	$f17, FP_ARG_REGS + 8($15)
	stt	$f18, FP_ARG_REGS + 16($15)
	stt	$f19, FP_ARG_REGS + 24($15)
	stt	$f20, FP_ARG_REGS + 32($15)
	stt	$f21, FP_ARG_REGS + 40($15)
	stq	$16, ARG_REGS($15)
	stq	$17, ARG_REGS + 8($15)
	stq	$18, ARG_REGS + 16($15)
	stq	$19, ARG_REGS + 24($15)
	stq	$20, ARG_REGS + 32($15)
	stq	$21, ARG_REGS + 40($15)
	load_gp

	/* The size of the frame that the function needs, and BACKOFF.  */
	lda	$0, FRAME_SIZE + BACKOFF($15)
	subq	$0, $22, $0
	stq	$0, NEW_SIZE($15)
	stq	$23, ARG_SIZE($15)

	/* void __morestack_block_signals (void)  */
	call	__morestack_block_signals

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	lda	$16, NEW_SIZE($15)
	lda	$17, FRAME_SIZE($15)
	ldq	$18, ARG_SIZE($15)
	call	__generic_morestack

	/* Use the new stack.  It starts with the copied arguments.  */
	mov	$0, $30
	ldq	$1, NEW_SIZE($15)
	set_limit $LEHB0

	/* void __morestack_unblock_signals (void)  */
	call	__morestack_unblock_signals

	/* Continue the function on the new stack.  */
	ldq	$1, CHAIN_REG($15)
	ldq	$8, ARGP_REG($15)
	ldt	$f16, FP_ARG_REGS($15)
	ldt	$f17, FP_ARG_REGS + 8($15)
	ldt	$f18, FP_ARG_REGS + 16($15)
	ldt	$f19, FP_ARG_REGS + 24($15)
	ldt	$f20, FP_ARG_REGS + 32($15)
	ldt	$f21, FP_ARG_REGS + 40($15)
	ldq	$16, ARG_REGS($15)
	ldq	$17, ARG_REGS + 8($15)
	ldq	$18, ARG_REGS + 16($15)
	ldq	$19, ARG_REGS + 24($15)
	ldq	$20, ARG_REGS + 32($15)
	ldq	$21, ARG_REGS + 40($15)
	ldq	$29, GP_REG($15)
	ldq	$27, CONTINUE($15)
	jsr	$26, ($27), 0
	ldgp	$29, 0($26)

	/* Save the result.  */
	stq	$0, ARG_REGS($15)
	stq	$1, ARG_REGS + 8($15)
	stt	$f0, FP_ARG_REGS($15)
	stt	$f1, FP_ARG_REGS + 8($15)

	call	__morestack_block_signals

	/* void *__generic_releasestack (size_t *pavailable)  */
	lda	$16, NEW_SIZE($15)
	call	__generic_releasestack
	ldq	$1, NEW_SIZE($15)
	set_limit $LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	mov	$15, $30
	call	__morestack_unblock_signals

	ldq	$0, ARG_REGS($15)
	ldq	$1, ARG_REGS + 8($15)
	ldt	$f0, FP_ARG_REGS($15)
	ldt	$f1, FP_ARG_REGS + 8($15)
	/* A direct call expects that the function does not change the GP.  */
	ldq	$29, GP_REG($15)
	.cfi_remember_state
	ldq	$26, RA_REG($30)
	ldq	$15, FP_REG($30)
	.cfi_restore 26
	.cfi_restore 15
	.cfi_def_cfa 30, FRAME_SIZE
	lda	$30, FRAME_SIZE($30)
	.cfi_def_cfa_offset 0
	ret	$31, ($26), 1

	/* The unwinder calls this cleanup if an exception leaves the code
	   between $LEHB0 and $LEHE0.  */
$L1:
	.cfi_restore_state
	stq	$16, ARG_REGS($15)	/* The exception.  */
	load_gp
	call	__morestack_block_signals

	/* size_t __generic_findstack (void *stack)  */
	mov	$15, $16
	call	__generic_findstack
	mov	$0, $1
	mov	$15, $0
	set_limit $L2

	/* The unwinder must not run on the segment that has just been
	   released: a function that it calls could get this segment.  */
	mov	$15, $30
	call	__morestack_unblock_signals

	ldq	$16, ARG_REGS($15)
	jsr	$26, _Unwind_Resume
	.cfi_endproc
	.size	__morestack, .-__morestack

/* The exception table with the cleanup.  */

	.section .gcc_except_table, "a", @progbits
	.align	2
$LLSDA1:
	.byte	0xff			/* @LPStart format (omit)  */
	.byte	0xff			/* @TType format (omit)  */
	.byte	0x1			/* call-site format (uleb128)  */
	.uleb128 $LLSDACSE1 - $LLSDACSB1
$LLSDACSB1:
	.uleb128 $LEHB0 - $LFB1		/* start of the region  */
	.uleb128 $LEHE0 - $LEHB0	/* length  */
	.uleb128 $L1 - $LFB1		/* landing pad  */
	.uleb128 0			/* action: a cleanup  */
$LLSDACSE1:

	.hidden	DW.ref.__gcc_personality_v0
	.weak	DW.ref.__gcc_personality_v0
	.section .data.DW.ref.__gcc_personality_v0, "awG", @progbits, DW.ref.__gcc_personality_v0, comdat
	.align	3
	.type	DW.ref.__gcc_personality_v0, @object
DW.ref.__gcc_personality_v0:
	.quad	__gcc_personality_v0
	.size	DW.ref.__gcc_personality_v0, .-DW.ref.__gcc_personality_v0

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	.text
	.align	4
	.globl	__stack_split_initialize
	.hidden	__stack_split_initialize
	.type	__stack_split_initialize, @function
	.usepv	__stack_split_initialize, std
__stack_split_initialize:
	.cfi_startproc
	ldgp	$29, 0($27)
	lda	$1, -0x4000($30)
	rduniq
	stq	$1, STACK_LIMIT($0)
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
	mov	$30, $16
	lda	$17, 0x4000($31)
	jmp	$31, __generic_morestack_set_initial_sp
	.cfi_endproc
	.size	__stack_split_initialize, .-__stack_split_initialize

/* void *__morestack_get_guard (void) returns the stack limit.  */

	.align	4
	.globl	__morestack_get_guard
	.hidden	__morestack_get_guard
	.type	__morestack_get_guard, @function
	.usepv	__morestack_get_guard, no
__morestack_get_guard:
	.cfi_startproc
	rduniq
	ldq	$0, STACK_LIMIT($0)
	ret	$31, ($26), 1
	.cfi_endproc
	.size	__morestack_get_guard, .-__morestack_get_guard

/* void __morestack_set_guard (void *) sets the stack limit.  */

	.align	4
	.globl	__morestack_set_guard
	.hidden	__morestack_set_guard
	.type	__morestack_set_guard, @function
	.usepv	__morestack_set_guard, no
__morestack_set_guard:
	.cfi_startproc
	rduniq
	stq	$16, STACK_LIMIT($0)
	ret	$31, ($26), 1
	.cfi_endproc
	.size	__morestack_set_guard, .-__morestack_set_guard

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	.align	4
	.globl	__morestack_make_guard
	.hidden	__morestack_make_guard
	.type	__morestack_make_guard, @function
	.usepv	__morestack_make_guard, no
__morestack_make_guard:
	.cfi_startproc
	subq	$16, $17, $0
	lda	$0, BACKOFF($0)
	ret	$31, ($26), 1
	.cfi_endproc
	.size	__morestack_make_guard, .-__morestack_make_guard

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", @init_array
	.align	3
	.quad	__stack_split_initialize
	.quad	__morestack_load_mmap

	.section .note.GNU-stack, "", @progbits
	.section .note.GNU-split-stack, "", @progbits
	.section .note.GNU-no-split-stack, "", @progbits
