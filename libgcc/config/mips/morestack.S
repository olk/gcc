/* Support for -fsplit-stack on MIPS.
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

/* An executable stack is *not* required for these functions.  */
#include "gnustack.h"

/* The other ABIs do not support split stacks.  */
#if ((defined _ABIO32 && _MIPS_SIM == _ABIO32)				\
     || (defined _ABI64 && _MIPS_SIM == _ABI64))

/* BACKOFF is the excess space needed to call ld.so resolver for lazy plt
   resolution, and for the C++ runtime, which has no split stacks: a function
   can throw an exception close to the end of its stack, and no linker gives it
   more.  This also includes the 256 bytes that a small function may use
   without a check (SPLIT_STACK_AVAILABLE in mips.cc).

   STACK_LIMIT is the offset of the stack limit from the thread pointer.  This
   is tcbhead_t.private of glibc, which glibc does not use.

   The other values describe the frame of __morestack on the old stack.  The
   offsets are relative to $30.  __splitstack_find knows the size.  The
   registers $4 and higher are at the top: with n64, a variadic function expects
   them directly below its arguments on the stack.  With o32, the first 16 bytes
   are for the functions that __morestack calls.  */

#if _MIPS_SIM == _ABIO32
#define BACKOFF		8960
#define STACK_LIMIT	-0x7004
#define FP_REGS		16	/* $f0, $f2, $f12, $f14 */
#define GP_REGS		48	/* $2, $3, $15, $25 */
#define ARG_REGS	96	/* $4 to $7 */
#define FRAME_SIZE	112
#define REG_SIZE	4
#define REG_L		lw
#define REG_S		sw
#define PTR_ADDU	addu
#define PTR_ADDIU	addiu
#define PTR_SUBU	subu
#define PTR_WORD	.word
#define PTR_ALIGN	2
#else
#define BACKOFF		15616
#define STACK_LIMIT	-0x7008
#define FP_REGS		0	/* $f0, $f2, $f12 to $f19 */
#define GP_REGS		80	/* $2, $3, $15, $25 */
#define ARG_REGS	176	/* $4 to $11 */
#define FRAME_SIZE	240
#define REG_SIZE	8
#define REG_L		ld
#define REG_S		sd
#define PTR_ADDU	daddu
#define PTR_ADDIU	daddiu
#define PTR_SUBU	dsubu
#define PTR_WORD	.dword
#define PTR_ALIGN	3
#endif

#define NEXT		(GP_REGS + 4 * REG_SIZE)	/* $14 */
#define NEW_SIZE	(GP_REGS + 5 * REG_SIZE)
#define ARG_SIZE	(GP_REGS + 6 * REG_SIZE)
#define OUR_GP		(GP_REGS + 7 * REG_SIZE)
#define SAVED_GP	(GP_REGS + 8 * REG_SIZE)	/* $28 */
#define SAVED_FP	(GP_REGS + 9 * REG_SIZE)	/* $30 */
#define SAVED_RA	(GP_REGS + 10 * REG_SIZE)	/* $31 */

	.set	nomips16
	.set	nomicromips
	.set	noreorder

/* Compute the global pointer in register REG.  This must be at the start of
   FUNCTION, whose address is in register ADDR.  */
.macro	load_gp reg, addr, function
#if _MIPS_SIM == _ABIO32
	lui	\reg, %hi(_gp_disp)
	addiu	\reg, \reg, %lo(_gp_disp)
	addu	\reg, \reg, \addr
#else
	lui	\reg, %hi(%neg(%gp_rel(\function)))
	daddu	\reg, \reg, \addr
	daddiu	\reg, \reg, %lo(%neg(%gp_rel(\function)))
#endif
.endm

/* Call FUNCTION from __morestack.  $28 can have any value.  */
.macro	call function
	REG_L	$28, OUR_GP($30)
	nop
	REG_L	$25, %call16(\function)($28)
	nop
	jalr	$25
	nop
.endm

/* Load the thread pointer into $3.  The kernel emulates this instruction for
   processors that do not have it.  */
.macro	load_tp
#if !defined __mips_isa_rev || __mips_isa_rev < 2
	.set	push
	.set	mips32r2
#endif
	rdhwr	$3, $29
#if !defined __mips_isa_rev || __mips_isa_rev < 2
	.set	pop
#endif
.endm

/* Set the stack limit to $2 - $5 + BACKOFF: $2 is the stack pointer, and $5 is
   the size of the stack below it.  The label is for the store.  */
.macro	set_limit label
	PTR_SUBU $2, $2, $5
	PTR_ADDIU $2, $2, BACKOFF
	load_tp
\label:	REG_S	$2, STACK_LIMIT($3)
.endm

/* Save or restore the registers that can contain arguments and results, the
   address of the variadic arguments ($2), the static chain ($15) and the
   address of the function ($25).  */
.macro	general_regs insn
	\insn	$2, GP_REGS($30)
	\insn	$3, GP_REGS + REG_SIZE($30)
	\insn	$15, GP_REGS + 2 * REG_SIZE($30)
	\insn	$25, GP_REGS + 3 * REG_SIZE($30)
	\insn	$4, ARG_REGS($30)
	\insn	$5, ARG_REGS + REG_SIZE($30)
	\insn	$6, ARG_REGS + 2 * REG_SIZE($30)
	\insn	$7, ARG_REGS + 3 * REG_SIZE($30)
#if _MIPS_SIM == _ABI64
	\insn	$8, ARG_REGS + 32($30)
	\insn	$9, ARG_REGS + 40($30)
	\insn	$10, ARG_REGS + 48($30)
	\insn	$11, ARG_REGS + 56($30)
#endif
.endm

/* The same for the floating-point registers.  The functions in C that we call
   could change them.  INSN is l or s.  With 32-bit registers, an instruction
   for a double also handles the next register.  */
.macro	float_regs insn
#ifdef __mips_soft_float
#elif defined __mips_single_float
	\insn\().s	$f0, FP_REGS($30)
	\insn\().s	$f1, FP_REGS + 4($30)
	\insn\().s	$f2, FP_REGS + 8($30)
	\insn\().s	$f3, FP_REGS + 12($30)
	\insn\().s	$f12, FP_REGS + 16($30)
	\insn\().s	$f13, FP_REGS + 20($30)
	\insn\().s	$f14, FP_REGS + 24($30)
	\insn\().s	$f15, FP_REGS + 28($30)
#if _MIPS_SIM == _ABI64
	\insn\().s	$f16, FP_REGS + 32($30)
	\insn\().s	$f17, FP_REGS + 36($30)
	\insn\().s	$f18, FP_REGS + 40($30)
	\insn\().s	$f19, FP_REGS + 44($30)
#endif
#else
	\insn\().d	$f0, FP_REGS($30)
	\insn\().d	$f2, FP_REGS + 8($30)
	\insn\().d	$f12, FP_REGS + 16($30)
	\insn\().d	$f14, FP_REGS + 24($30)
#if _MIPS_SIM == _ABI64
	\insn\().d	$f13, FP_REGS + 32($30)
	\insn\().d	$f15, FP_REGS + 40($30)
	\insn\().d	$f16, FP_REGS + 48($30)
	\insn\().d	$f17, FP_REGS + 56($30)
	\insn\().d	$f18, FP_REGS + 64($30)
	\insn\().d	$f19, FP_REGS + 72($30)
#endif
#endif
.endm

	.text

/* A function jumps to __morestack at its start if there is not enough stack:

	rdhwr	$3, $29
	lw	$3, STACK_LIMIT($3)
	addiu	$12, $29, -<size of the frame>
	sltu	$3, $12, $3
	beq	$3, $0, .Lenough
	nop
	<load the address of __morestack into $24>
	jalr	$14, $24
	li	$13, <size of the arguments on the stack>
   .Lenough:

   __morestack copies the arguments to a new stack segment, calls the address
   in $14, and returns to the caller of the function when this call returns.
   $31 still contains the return address.  A variadic function has the address
   of its arguments on the old stack in $2.  With o32, it also sets bit 0 of
   $13, and __morestack stores the registers for arguments in the frame of the
   caller.

   This preserves $2, $4 to $7 (with n64: to $11), $15, $25, $28 and the
   floating-point registers for arguments.  */

	.align	2
	.globl	__morestack
	.hidden	__morestack
	.type	__morestack, @function
	.ent	__morestack
__morestack:
.LFB1:
	.frame	$30, FRAME_SIZE, $31
	.mask	0xd0000000, SAVED_RA - FRAME_SIZE
	.fmask	0x00000000, 0
	.cfi_startproc
	/* If an exception leaves this frame, a cleanup restores the stack
	   limit.  */
	.cfi_personality 0x80, DW.ref.__gcc_personality_v0
	.cfi_lsda 0, .LLSDA1
	load_gp	$3, $24, __morestack
	PTR_ADDIU $29, $29, -FRAME_SIZE
	.cfi_def_cfa_offset FRAME_SIZE
	REG_S	$31, SAVED_RA($29)
	.cfi_offset 31, SAVED_RA - FRAME_SIZE
	REG_S	$30, SAVED_FP($29)
	.cfi_offset 30, SAVED_FP - FRAME_SIZE
	REG_S	$28, SAVED_GP($29)
	.cfi_offset 28, SAVED_GP - FRAME_SIZE
	move	$30, $29
	.cfi_def_cfa_register 30

	REG_S	$3, OUR_GP($30)
	REG_S	$14, NEXT($30)
	general_regs REG_S
	float_regs s

	/* The size of the frame that the function needs, and BACKOFF.  */
	PTR_ADDIU $3, $30, FRAME_SIZE
	PTR_SUBU $3, $3, $12
	PTR_ADDIU $3, $3, BACKOFF
	REG_S	$3, NEW_SIZE($30)

#if _MIPS_SIM == _ABIO32
	andi	$3, $13, 1
	beq	$3, $0, 1f
	subu	$13, $13, $3
	sw	$4, FRAME_SIZE($30)
	sw	$5, FRAME_SIZE + 4($30)
	sw	$6, FRAME_SIZE + 8($30)
	sw	$7, FRAME_SIZE + 12($30)
1:
#endif
	REG_S	$13, ARG_SIZE($30)

	/* void __morestack_block_signals (void)  */
	call	__morestack_block_signals

	/* void *__generic_morestack (size_t *pframe_size, void *old_stack,
				      size_t param_size)  */
	PTR_ADDIU $4, $30, NEW_SIZE
	PTR_ADDIU $5, $30, FRAME_SIZE
	REG_L	$6, ARG_SIZE($30)
	call	__generic_morestack

	/* Use the new stack.  It starts with the copied arguments.  With o32,
	   these include the area for register arguments, which the next
	   function may use.  */
	REG_L	$5, NEW_SIZE($30)
	move	$29, $2
	set_limit .LEHB0

	/* void __morestack_unblock_signals (void)  */
	call	__morestack_unblock_signals

	/* Continue the function on the new stack.  */
	float_regs l
	general_regs REG_L
	REG_L	$14, NEXT($30)
	REG_L	$28, SAVED_GP($30)
	jalr	$14
	nop

	/* Save the result.  */
	general_regs REG_S
	float_regs s

	call	__morestack_block_signals

	/* void *__generic_releasestack (size_t *pavailable)  */
	PTR_ADDIU $4, $30, NEW_SIZE
	call	__generic_releasestack
	REG_L	$5, NEW_SIZE($30)
	nop
	set_limit .LEHE0

	/* Use the old stack again.  This must happen before signals are
	   unblocked: a signal handler could get the segment that we have just
	   released.  */
	move	$29, $30
	call	__morestack_unblock_signals

	float_regs l
	general_regs REG_L
	.cfi_remember_state
	REG_L	$28, SAVED_GP($29)
	REG_L	$31, SAVED_RA($29)
	.cfi_def_cfa 29, FRAME_SIZE
	REG_L	$30, SAVED_FP($29)
	.cfi_restore 28
	.cfi_restore 31
	.cfi_restore 30
	PTR_ADDIU $29, $29, FRAME_SIZE
	.cfi_def_cfa_offset 0
	jr	$31
	nop

	/* The unwinder calls this cleanup if an exception leaves the code
	   between .LEHB0 and .LEHE0.  */
.L1:
	.cfi_restore_state
	REG_S	$4, ARG_REGS($30)	/* The exception.  */
	call	__morestack_block_signals

	/* size_t __generic_findstack (void *stack)  */
	move	$4, $30
	call	__generic_findstack
	move	$5, $2
	move	$2, $30
	set_limit .L2

	/* Other functions can get the segment now, as above.  */
	move	$29, $30
	call	__morestack_unblock_signals

	REG_L	$4, ARG_REGS($30)
	call	_Unwind_Resume
	.cfi_endproc
	.end	__morestack
	.size	__morestack, .-__morestack

/* The exception table with the cleanup.  */

	.section .gcc_except_table, "a", @progbits
	.align	2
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
	.section .data.rel.local.DW.ref.__gcc_personality_v0, "awG", @progbits, DW.ref.__gcc_personality_v0, comdat
	.align	PTR_ALIGN
	.type	DW.ref.__gcc_personality_v0, @object
	.size	DW.ref.__gcc_personality_v0, REG_SIZE
DW.ref.__gcc_personality_v0:
	PTR_WORD __gcc_personality_v0

/* Set the stack limit when the program or a new thread starts.  We do not know
   the size of the stack, but there should be at least 16K.  */

	.text
	.align	2
	.globl	__stack_split_initialize
	.hidden	__stack_split_initialize
	.type	__stack_split_initialize, @function
	.ent	__stack_split_initialize
__stack_split_initialize:
	.frame	$29, 0, $31
	.cfi_startproc
	load_gp	$2, $25, __stack_split_initialize
	load_tp
	/* void __generic_morestack_set_initial_sp (void *sp, size_t len)  */
#if _MIPS_SIM == _ABIO32
	lw	$25, %got(__generic_morestack_set_initial_sp)($2)
#else
	ld	$25, %got_disp(__generic_morestack_set_initial_sp)($2)
#endif
	PTR_ADDIU $4, $29, -0x4000
	REG_S	$4, STACK_LIMIT($3)
	move	$4, $29
	jr	$25
	li	$5, 0x4000
	.cfi_endproc
	.end	__stack_split_initialize
	.size	__stack_split_initialize, .-__stack_split_initialize

/* void *__morestack_get_guard (void) returns the stack limit.  */

	.align	2
	.globl	__morestack_get_guard
	.hidden	__morestack_get_guard
	.type	__morestack_get_guard, @function
	.ent	__morestack_get_guard
__morestack_get_guard:
	.frame	$29, 0, $31
	.cfi_startproc
	load_tp
	REG_L	$2, STACK_LIMIT($3)
	jr	$31
	nop
	.cfi_endproc
	.end	__morestack_get_guard
	.size	__morestack_get_guard, .-__morestack_get_guard

/* void __morestack_set_guard (void *) sets the stack limit.  */

	.align	2
	.globl	__morestack_set_guard
	.hidden	__morestack_set_guard
	.type	__morestack_set_guard, @function
	.ent	__morestack_set_guard
__morestack_set_guard:
	.frame	$29, 0, $31
	.cfi_startproc
	load_tp
	jr	$31
	REG_S	$4, STACK_LIMIT($3)
	.cfi_endproc
	.end	__morestack_set_guard
	.size	__morestack_set_guard, .-__morestack_set_guard

/* void *__morestack_make_guard (void *stack, size_t size) returns the stack
   limit for a stack.  */

	.align	2
	.globl	__morestack_make_guard
	.hidden	__morestack_make_guard
	.type	__morestack_make_guard, @function
	.ent	__morestack_make_guard
__morestack_make_guard:
	.frame	$29, 0, $31
	.cfi_startproc
	PTR_SUBU $2, $4, $5
	jr	$31
	PTR_ADDIU $2, $2, BACKOFF
	.cfi_endproc
	.end	__morestack_make_guard
	.size	__morestack_make_guard, .-__morestack_make_guard

/* Make __stack_split_initialize a high priority constructor.  */

	.section .init_array.00000, "aw", @init_array
	.align	PTR_ALIGN
	PTR_WORD __stack_split_initialize
	PTR_WORD __morestack_load_mmap

	.section .note.GNU-split-stack, "", @progbits
	.section .note.GNU-no-split-stack, "", @progbits

#endif /* o32 or n64 */
