/* Support for -fsplit-stack on 64-bit SPARC.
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
#ifdef __arch64__

/* Excess space needed to call ld.so resolver for lazy plt resolution, and for
   the C++ runtime, which has no split stacks: a function can throw an
   exception close to the end of its stack, and no linker gives it more.  This
   also includes the 256 bytes that a small function may use without a check
   (SPLIT_STACK_AVAILABLE in sparc.cc).  */
#define BACKOFF		9728

/* The offset of the stack limit from %g7.  These bytes are padding in struct
   pthread of glibc.  The limit has the same bias as %sp, so that functions can
   compare the two.  */
#define STACK_LIMIT	0x38

#define BIAS		2047

/* What a function finds at %sp + BIAS when it starts: the place for the
   register window of its caller, and the arguments.  The first 48 bytes of the
   latter are for the arguments in registers.  The function can use them, and
   passes the return address there.  */
#define ARGS		128
#define RETURN_ADDR	(ARGS + 8)

/* The frame of __morestack on the old stack.  It starts with the place for a
   register window and six arguments.  The offsets are relative to %fp + BIAS.
   __splitstack_find knows the size.  */
#define FP_REGS		-128	/* %f0 to %f31 */
#define NEW_SIZE	-136
#define FRAME_SIZE	320

	.register	%g2, #ignore
	.register	%g3, #ignore
	.register	%g7, #ignore

/* Save or load the registers for floating-point arguments and results.  The
   functions in C that we call could change them.  */
.macro	save_fp_regs
	.irp	n, 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30
	std	%f\n, [%fp + BIAS + FP_REGS + 4 * \n]
	.endr
.endm

.macro	load_fp_regs
	.irp	n, 0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30
	ldd	[%fp + BIAS + FP_REGS + 4 * \n], %f\n
	.endr
.endm

/* Set the stack limit.  %o0 is an address on the stack, and %o1 is the size of
   the stack below it.  The label is for the store.  */
.macro	set_limit label
	sub	%o0, %o1, %o0
	set	BACKOFF, %o1
	add	%o0, %o1, %o0
	sub	%o0, BIAS, %o0
\label:	stx	%o0, [%g7 + STACK_LIMIT]
.endm

	.text
	.align	32

/* A function calls __morestack at its start if there is not enough stack:

	ldx	[%g7 + 0x38], %g1
	cmp	%sp, %g1
	bgeu,pt	%xcc, .Lenough
	 nop
	sub	%sp, <size of the frame>, %g4
	stx	%o7, [%sp + BIAS + RETURN_ADDR]
	call	__morestack
	 mov	<size of the arguments on the stack>, %g1
   .Lenough:
	save	%sp, -<size of the frame>, %sp

   This happens before the function has its own register window.  __morestack
   copies the arguments to a new stack segment, calls the function behind the
   call above, and returns to the caller of the function when this call returns.

   While the function runs, %sp of __morestack points to the new segment.  Its
   register window goes there if it has to be saved, so that the function has a
   normal caller.

   This preserves %o0 to %o5, %g5 (the static chain), %f0 to %f31, and also %g2,
   %g3 and %gsr, which can belong to the application.  */

	.global	__morestack
	.hidden	__morestack
	.type	__morestack, #function
__morestack:
.LFB1:
	.cfi_startproc
	/* If an exception leaves this frame, a cleanup restores the stack
	   limit.  */
	.cfi_personality 0x9b, DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b, .LLSDA1
	.cfi_remember_state
	.cfi_offset %o7, RETURN_ADDR
	save	%sp, -FRAME_SIZE, %sp
	.cfi_def_cfa_register %fp
	.cfi_window_save

	/* The functions in C do not change the local and in registers.  */
	mov	%i7, %l0
	ldx	[%fp + BIAS + RETURN_ADDR], %i7
	.cfi_register %o7, %i7
	mov	%g1, %l1
	mov	%g5, %l2
	mov	%g2, %l3
	mov	%g3, %l4
#ifdef __VIS__
	rd	%gsr, %l5
#endif
	save_fp_regs

	/* The size of the frame that the function needs, the place for our
	   register window, and BACKOFF.  */
	sub	%fp, %g4, %o0
	set	ARGS + BACKOFF, %o1
	add	%o0, %o1, %o0
	stx	%o0, [%fp + BIAS + NEW_SIZE]

	/* void __morestack_block_signals (void)  */
	call	__morestack_block_signals
	 nop

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	add	%fp, BIAS + NEW_SIZE, %o0
	add	%fp, BIAS + ARGS, %o1
	call	__generic_morestack
	 mov	%l1, %o2

	/* Use the new stack.  It starts with the copied arguments.  */
	sub	%o0, BIAS + ARGS, %sp
	ldx	[%fp + BIAS + NEW_SIZE], %o1
	set_limit .LEHB0

	/* void __morestack_unblock_signals (void)  */
	call	__morestack_unblock_signals
	 nop

	/* Continue the function on the new stack.  */
	load_fp_regs
#ifdef __VIS__
	wr	%l5, 0, %gsr
#endif
	mov	%l4, %g3
	mov	%l3, %g2
	mov	%l2, %g5
	mov	%i0, %o0
	mov	%i1, %o1
	mov	%i2, %o2
	mov	%i3, %o3
	mov	%i4, %o4
	jmpl	%l0 + 8, %o7
	 mov	%i5, %o5

	/* Save the result.  */
	mov	%o0, %i0
	mov	%o1, %i1
	mov	%o2, %i2
	mov	%o3, %i3
	mov	%g2, %l3
	mov	%g3, %l4
#ifdef __VIS__
	rd	%gsr, %l5
#endif
	save_fp_regs

	call	__morestack_block_signals
	 nop

	/* void *__generic_releasestack (size_t *pavailable)  */
	call	__generic_releasestack
	 add	%fp, BIAS + NEW_SIZE, %o0
	ldx	[%fp + BIAS + NEW_SIZE], %o1
	set_limit .LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	sub	%fp, FRAME_SIZE, %sp
	call	__morestack_unblock_signals
	 nop

	load_fp_regs
#ifdef __VIS__
	wr	%l5, 0, %gsr
#endif
	mov	%l4, %g3
	mov	%l3, %g2
	return	%i7 + 8
	/* The caller has its register window back.  */
	.cfi_restore_state
	 nop

	/* The unwinder calls this cleanup if an exception leaves the code
	   between .LEHB0 and .LEHE0.  The exception is in %i0.  */
.L1:
	.cfi_def_cfa_register %fp
	.cfi_window_save
	.cfi_register %o7, %i7
	call	__morestack_block_signals
	 nop

	/* size_t __generic_findstack (void *stack)  */
	call	__generic_findstack
	 add	%fp, BIAS + ARGS, %o0
	mov	%o0, %o1
	add	%fp, BIAS + ARGS, %o0
	set_limit .L2

	/* The segment that the exception leaves is free now.  Do not use it for
	   the unwinder: the functions that it calls, or a signal handler, could
	   get this segment.  */
	sub	%fp, FRAME_SIZE, %sp
	call	__morestack_unblock_signals
	 nop

	call	_Unwind_Resume
	 mov	%i0, %o0
	nop
	.cfi_endproc
	.size	__morestack, .-__morestack

/* The exception table with the cleanup.  */

	.section .gcc_except_table, "a", %progbits
	.align	4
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
	.align	8
	.type	DW.ref.__gcc_personality_v0, #object
DW.ref.__gcc_personality_v0:
	.xword	__gcc_personality_v0
	.size	DW.ref.__gcc_personality_v0, .-DW.ref.__gcc_personality_v0

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	.text
	.align	32
	.global	__stack_split_initialize
	.hidden	__stack_split_initialize
	.type	__stack_split_initialize, #function
__stack_split_initialize:
	.cfi_startproc
	set	0x4000, %o1
	sub	%sp, %o1, %o0
	stx	%o0, [%g7 + STACK_LIMIT]
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
	add	%sp, BIAS, %o0
	mov	%o7, %g1
	.cfi_register %o7, %g1
	call	__generic_morestack_set_initial_sp
	 mov	%g1, %o7
	.cfi_endproc
	.size	__stack_split_initialize, .-__stack_split_initialize

/* void *__morestack_get_guard (void) returns the stack limit.  */

	.align	32
	.global	__morestack_get_guard
	.hidden	__morestack_get_guard
	.type	__morestack_get_guard, #function
__morestack_get_guard:
	.cfi_startproc
	jmp	%o7 + 8
	 ldx	[%g7 + STACK_LIMIT], %o0
	.cfi_endproc
	.size	__morestack_get_guard, .-__morestack_get_guard

/* void __morestack_set_guard (void *) sets the stack limit.  */

	.align	32
	.global	__morestack_set_guard
	.hidden	__morestack_set_guard
	.type	__morestack_set_guard, #function
__morestack_set_guard:
	.cfi_startproc
	jmp	%o7 + 8
	 stx	%o0, [%g7 + STACK_LIMIT]
	.cfi_endproc
	.size	__morestack_set_guard, .-__morestack_set_guard

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	.align	32
	.global	__morestack_make_guard
	.hidden	__morestack_make_guard
	.type	__morestack_make_guard, #function
__morestack_make_guard:
	.cfi_startproc
	sub	%o0, %o1, %o0
	set	BACKOFF, %o1
	add	%o0, %o1, %o0
	jmp	%o7 + 8
	 sub	%o0, BIAS, %o0
	.cfi_endproc
	.size	__morestack_make_guard, .-__morestack_make_guard

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", %init_array
	.align	8
	.xword	__stack_split_initialize
	.xword	__morestack_load_mmap

	.section .note.GNU-split-stack, "", %progbits
	.section .note.GNU-no-split-stack, "", %progbits

#endif /* __arch64__ */

	.section .note.GNU-stack, "", %progbits
