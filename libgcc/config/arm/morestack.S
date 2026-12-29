/* Support for -fsplit-stack on 32-bit Arm.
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

/* Only processors with the full instruction sets have a register for the
   thread pointer.  The linker makes the calls between Thumb and ARM code
   work, so this file needs only one version.  */
#if (defined __ARM_EABI__ && !defined __FDPIC__ \
     && (defined __ARM_ARCH_ISA_ARM || defined __thumb2__))

/* Excess space needed to call ld.so resolver for lazy plt resolution, and for
   the C++ runtime, which has no split stacks: a function can throw an
   exception close to the end of its stack, and no linker gives it more.  This
   also includes the 256 bytes that a small function may use without a check
   (SPLIT_STACK_AVAILABLE in arm.cc).  */
#define BACKOFF		5120

/* The offset of the stack limit from the thread pointer.  This is
   tcbhead_t.private of glibc, which glibc does not use.  */
#define STACK_LIMIT	4

/* The frame of __morestack on the old stack.  The offsets are relative to r7.
   The function pushes the registers from SAVED_REGS on, see
   arm_output_split_stack_call in arm.cc.  __splitstack_find knows the
   size.  */
#define VFP_REGS	0	/* d0 to d7 */
#define NEW_SIZE	64
#define ARG_SIZE	68	/* and the flag for the VFP registers */
#define CONTINUE	72	/* the address behind the call of __morestack */
#define SAVED_R7	76
#define SAVED_REGS	80	/* r4, r5, ip, lr */
#define ARG_REGS	96	/* r0 to r3 */
#define FRAME_SIZE	112

	.syntax	unified

	/* This code preserves the 8-byte alignment of the stack.  */
	.eabi_attribute 25, 1

#if __ARM_ARCH < 5
	/* This code runs only on later processors, but the object file can be
	   part of a library for older ones.  */
	.arch	armv5t
# ifdef __ARM_ARCH_4T__
	.object_arch armv4t
# else
	.object_arch armv4
# endif
#endif

#ifdef __thumb2__
	.thumb
#else
	.arm
#endif

	.cfi_sections .debug_frame

.macro	start_function name
	.p2align 2
	.global	\name
	.hidden	\name
	.type	\name, %function
#ifdef __thumb2__
	.thumb_func
#endif
\name:
	.fnstart
	.cfi_startproc
.endm

.macro	end_function name
	.cfi_endproc
	.fnend
	.size	\name, . - \name
.endm

/* Save or restore d0 to d7 if bit 0 of r5 is set.  The mnemonics of the VFP
   instructions, vstmia and vldmia, would need an assembler option for an
   FPU.  */
.macro	vfp_regs insn
	tst	r5, #1
	beq	1f
	\insn	p11, cr0, [r7], {16}
1:
.endm

/* Set the stack limit to r0 - r1 + BACKOFF: r0 is the stack pointer, and r1 is
   the size of the stack below it.  The label is for the store.  */
.macro	set_limit label
	sub	r0, r0, r1
	add	r0, r0, #BACKOFF
	mrc	p15, 0, r1, c13, c0, 3
\label:
	str	r0, [r1, #STACK_LIMIT]
.endm

	.text

/* A function calls __morestack at its start if there is not enough stack:

	mrc	p15, 0, ip, c13, c0, 3
	ldr	ip, [ip, #4]
	subs	ip, sp, ip
	cmphs	ip, #<size of the frame>
	bhs	.Lenough
	push	{r0, r1, r2, r3}
	push	{r4, r5, ip, lr}
	mov	r4, #<size of the frame>
	mov	r5, #<size of the arguments on the stack, plus the flag>
	bl	__morestack
   .Lenough:

   __morestack copies the arguments to a new stack segment, calls the address
   behind the BL instruction, and returns to the caller of the function when
   this call returns.  The low bit of r5 is set if VFP registers can have
   arguments or the result.

   A variadic function has the address of its arguments on the stack in ip.  It
   finds the ones from r0 to r3 directly below them, where the function has
   pushed them.

   This preserves r0 to r3, ip (the static chain) and d0 to d7.  Of the
   registers that belong to the caller of the function, only r7 has another
   value when the function continues.  */

	start_function __morestack
.LFB1:
	.cfi_def_cfa 13, FRAME_SIZE - SAVED_REGS
	.cfi_offset 4, SAVED_REGS - FRAME_SIZE
	.cfi_offset 5, SAVED_REGS + 4 - FRAME_SIZE
	.cfi_offset 14, SAVED_REGS + 12 - FRAME_SIZE
	.pad	#FRAME_SIZE - ARG_REGS
	.save	{r4, r5, ip, lr}

	sub	sp, sp, #SAVED_REGS
	.cfi_def_cfa_offset FRAME_SIZE
	str	r7, [sp, #SAVED_R7]
	.cfi_offset 7, SAVED_R7 - FRAME_SIZE
	.save	{r7}
	str	lr, [sp, #CONTINUE]
	mov	r7, sp
	.cfi_def_cfa_register 7
	.pad	#SAVED_R7
	.setfp	r7, sp

	vfp_regs stc

	/* The size of the frame that the function needs, and BACKOFF.  */
	add	r4, r4, #BACKOFF
	str	r4, [r7, #NEW_SIZE]
	str	r5, [r7, #ARG_SIZE]

	/* void __morestack_block_signals (void)  */
	bl	__morestack_block_signals

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	add	r0, r7, #NEW_SIZE
	add	r1, r7, #FRAME_SIZE
	bic	r2, r5, #1
	bl	__generic_morestack

	/* Use the new stack.  It starts with the copied arguments.  */
	mov	sp, r0
	ldr	r1, [r7, #NEW_SIZE]
	set_limit .LEHB0

	/* void __morestack_unblock_signals (void)  */
	bl	__morestack_unblock_signals

	/* Continue the function on the new stack.  */
	vfp_regs ldc
	add	r0, r7, #SAVED_REGS
	ldmia	r0!, {r4, r5, ip, lr}
	ldmia	r0, {r0, r1, r2, r3}
	ldr	lr, [r7, #CONTINUE]
	blx	lr

	/* Save the result.  */
	add	ip, r7, #ARG_REGS
	stmia	ip, {r0, r1, r2, r3}
	ldr	r5, [r7, #ARG_SIZE]
	vfp_regs stc

	bl	__morestack_block_signals

	/* void *__generic_releasestack (size_t *pavailable)  */
	add	r0, r7, #NEW_SIZE
	bl	__generic_releasestack
	ldr	r1, [r7, #NEW_SIZE]
	set_limit .LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	mov	sp, r7
	bl	__morestack_unblock_signals

	vfp_regs ldc
	.cfi_remember_state
	.cfi_def_cfa_register 13
	ldr	r7, [sp, #SAVED_R7]
	.cfi_restore 7
	add	sp, sp, #SAVED_REGS
	.cfi_def_cfa_offset FRAME_SIZE - SAVED_REGS
	pop	{r4, r5, ip, lr}
	.cfi_restore 4
	.cfi_restore 5
	.cfi_restore 14
	.cfi_def_cfa_offset FRAME_SIZE - ARG_REGS
	pop	{r0, r1, r2, r3}
	.cfi_def_cfa_offset 0
	bx	lr

	/* The unwinder calls this cleanup if an exception leaves the code
	   between .LEHB0 and .LEHE0.  */
.L1:
	.cfi_restore_state
	str	r0, [r7, #ARG_REGS]	/* The exception.  */
	bl	__morestack_block_signals

	/* size_t __generic_findstack (void *stack)  */
	mov	r0, r7
	bl	__generic_findstack
	mov	r1, r0
	mov	r0, r7
	set_limit .L2

	/* Continue on the old stack.  The next function that needs a new
	   stack segment gets the one that we have just left, while the
	   unwinder still runs.  */
	mov	sp, r7
	bl	__morestack_unblock_signals

	ldr	r0, [r7, #ARG_REGS]
	bl	_Unwind_Resume

	/* The exception table with the cleanup.  */
	.personality	__gcc_personality_v0
	.handlerdata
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
	.text
	end_function __morestack

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	start_function __stack_split_initialize
	sub	r0, sp, #0x4000
	mrc	p15, 0, r1, c13, c0, 3
	str	r0, [r1, #STACK_LIMIT]
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
	mov	r0, sp
	mov	r1, #0x4000
	b	__generic_morestack_set_initial_sp
	end_function __stack_split_initialize

/* void *__morestack_get_guard (void) returns the stack limit.  */

	start_function __morestack_get_guard
	mrc	p15, 0, r0, c13, c0, 3
	ldr	r0, [r0, #STACK_LIMIT]
	bx	lr
	end_function __morestack_get_guard

/* void __morestack_set_guard (void *) sets the stack limit.  */

	start_function __morestack_set_guard
	mrc	p15, 0, r1, c13, c0, 3
	str	r0, [r1, #STACK_LIMIT]
	bx	lr
	end_function __morestack_set_guard

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	start_function __morestack_make_guard
	sub	r0, r0, r1
	add	r0, r0, #BACKOFF
	bx	lr
	end_function __morestack_make_guard

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", %init_array
	.p2align 2
	.word	__stack_split_initialize(TARGET1)
	.word	__morestack_load_mmap(TARGET1)

	.section .note.GNU-split-stack, "", %progbits
	.section .note.GNU-no-split-stack, "", %progbits

#endif /* the full instruction sets */

	.section .note.GNU-stack, "", %progbits
