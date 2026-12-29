# PowerPC support for -fsplit-stack.
# Copyright (C) 2009-2026 Free Software Foundation, Inc.
# Contributed by Alan Modra <amodra@gmail.com>.

# This file is part of GCC.

# GCC is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License as published by the Free
# Software Foundation; either version 3, or (at your option) any later
# version.

# GCC is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or
# FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
# for more details.

# Under Section 7 of GPL version 3, you are granted additional
# permissions described in the GCC Runtime Library Exception, version
# 3.1, as published by the Free Software Foundation.

# You should have received a copy of the GNU General Public License and
# a copy of the GCC Runtime Library Exception along with this program;
# see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
# <http://www.gnu.org/licenses/>.

#include <auto-host.h>

#ifdef __powerpc64__

# The size of the frame header.  With ELFv1, this includes the
# parameter save area, because a called function may always store its
# register arguments there.  Besides the functions that are called
# here, this can be a function that the caller of __morestack jumps to
# at the end, when it runs on the new stack.
#if _CALL_ELF == 2
	.abiversion 2
#define PARAMS 32
#else
#define PARAMS 112
#endif
#define MORESTACK_FRAMESIZE	(PARAMS+96)
#define R2_SAVE			-MORESTACK_FRAMESIZE+PARAMS-8
#define PARAMREG_SAVE		-MORESTACK_FRAMESIZE+PARAMS+0
#define STATIC_CHAIN_SAVE	-MORESTACK_FRAMESIZE+PARAMS+64
#define R29_SAVE		-MORESTACK_FRAMESIZE+PARAMS+72
#define LINKREG_SAVE		-MORESTACK_FRAMESIZE+PARAMS+80
#define NEWSTACKSIZE_SAVE	-MORESTACK_FRAMESIZE+PARAMS+88

# Excess space needed to call ld.so resolver for lazy plt
# resolution, and for the C++ runtime, which has no split stacks: a
# function can throw an exception close to the end of its stack, and
# GNU ld does not give it more.  Rethrowing an exception needs the
# most, about 9700 bytes with ELFv2 and 10100 bytes with ELFv1.  Go uses
# sigaltstack so this doesn't need to also cover signal frame size.
#if _CALL_ELF == 2
#define BACKOFF 11264
#else
#define BACKOFF 11776
#endif
# Large excess allocated when calling non-split-stack code.
#define NON_SPLIT_STACK 0x100000


#if _CALL_ELF == 2

#define BODY_LABEL(name) name

#define ENTRY0(name)					\
	.global name;					\
	.hidden	name;					\
	.type name,@function;				\
name##:

#ifdef __PCREL__
#define ENTRY(name)					\
	ENTRY0(name);					\
	.localentry name, 1
#define JUMP_TARGET(name) name##@notoc
#else
#define ENTRY(name)					\
	ENTRY0(name);					\
0:	addis %r2,%r12,.TOC.-0b@ha;			\
        addi %r2,%r2,.TOC.-0b@l;			\
	.localentry name, .-name
#endif

#else

#define BODY_LABEL(name) .L.##name

#define ENTRY0(name)					\
	.global name;					\
	.hidden	name;					\
	.type name,@function;				\
	.pushsection ".opd","aw";			\
	.p2align 3;					\
name##: .quad BODY_LABEL (name), .TOC.@tocbase, 0;	\
	.popsection;					\
BODY_LABEL(name)##:

#define ENTRY(name) ENTRY0(name)

#endif

#define SIZE(name) .size name, .-BODY_LABEL(name)

#ifndef JUMP_TARGET
#define JUMP_TARGET(name) name
#endif

	.text
# Just like __morestack, but with larger excess allocation
ENTRY0(__morestack_non_split)
.LFB1:
	.cfi_startproc
# We use a cleanup to restore the tcbhead_t.__private_ss if
# an exception is thrown through this code.
#ifdef __PIC__
	.cfi_personality 0x9b,DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b,.LLSDA1
#else
	.cfi_personality 0x3,__gcc_personality_v0
	.cfi_lsda 0x3,.LLSDA1
#endif
# LR is already saved by the split-stack prologue code.
# We may as well have the unwinder skip over the call in the
# prologue too.
	.cfi_offset %lr,16

	addis %r12,%r12,-NON_SPLIT_STACK@h
	SIZE (__morestack_non_split)
# Fall through into __morestack


# This function is called with non-standard calling conventions.
# On entry, r12 is the requested stack pointer.  One version of the
# split-stack prologue that calls __morestack looks like
#	ld %r0,-0x7000-64(%r13)
#	addis %r12,%r1,-allocate@ha
#	addi %r12,%r12,-allocate@l
#	cmpld %r12,%r0
#	bge+ enough
#	mflr %r0
#	std %r0,16(%r1)
#	bl __morestack
#	ld %r0,16(%r1)
#	mtlr %r0
#	blr
# enough:
# The normal function prologue follows here, with a small addition at
# the end to set up the arg pointer.  The arg pointer is set up with:
#	addi %r12,%r1,offset
#	bge %cr7,.+8
#	mr %r12,%r29
#
# Note that the lr save slot 16(%r1) has already been used.
# r3 thru r11 possibly contain arguments and a static chain
# pointer for the function we're calling, so must be preserved.
# cr7 must also be preserved.

ENTRY0(__morestack)

#if _CALL_ELF == 2
# Functions with localentry bits of zero cannot make calls if those
# calls might change r2.  This is true generally, and also true for
# __morestack with its special calling convention.  When __morestack's
# caller is non-pcrel but libgcc is pcrel, the functions called here
# might modify r2.  r2 must be preserved on exit, and also restored
# for the call back to our caller.
	std %r2,R2_SAVE(%r1)
#endif

# Save parameter passing registers, our arguments, lr, r29
# and use r29 as a frame pointer.
	std %r3,PARAMREG_SAVE+0(%r1)
	sub %r3,%r1,%r12		# calculate requested stack size
	mflr %r12
	std %r4,PARAMREG_SAVE+8(%r1)
	std %r5,PARAMREG_SAVE+16(%r1)
	std %r6,PARAMREG_SAVE+24(%r1)
	std %r7,PARAMREG_SAVE+32(%r1)
	addi %r3,%r3,BACKOFF
	std %r8,PARAMREG_SAVE+40(%r1)
	std %r9,PARAMREG_SAVE+48(%r1)
	std %r10,PARAMREG_SAVE+56(%r1)
	std %r11,STATIC_CHAIN_SAVE(%r1)
	std %r29,R29_SAVE(%r1)
	std %r12,LINKREG_SAVE(%r1)
	std %r3,NEWSTACKSIZE_SAVE(%r1)	# new stack size
	mr %r29,%r1
#if _CALL_ELF == 2
	.cfi_offset %r2,R2_SAVE
#endif
	.cfi_offset %r29,R29_SAVE
	.cfi_def_cfa_register %r29
	stdu %r1,-MORESTACK_FRAMESIZE(%r1)

#if _CALL_ELF == 2 && !defined __PCREL__
# If this isn't a pcrel libgcc then the functions we call here will
# require r2 to be valid.  If __morestack is called from pcrel code r2
# won't be valid.  Set it up.
	bcl 20,31,1f
1:
	mflr %r12
	addis %r2,%r12,.TOC.-1b@ha
	addi %r2,%r2,.TOC.-1b@l
#endif

	# void __morestack_block_signals (void)
	bl JUMP_TARGET(__morestack_block_signals)

	# void *__generic_morestack (size_t *pframe_size,
	#			     void *old_stack,
	#			     size_t param_size)
	addi %r3,%r29,NEWSTACKSIZE_SAVE
	mr %r4,%r29
	li %r5,0			# no copying from old stack
	bl JUMP_TARGET(__generic_morestack)

# Start using new stack
	stdu %r29,-PARAMS(%r3)		# back-chain
	mr %r1,%r3

# Set __private_ss stack guard for the new stack.
	ld %r12,NEWSTACKSIZE_SAVE(%r29)	# modified size
	addi %r3,%r3,BACKOFF
	sub %r3,%r3,%r12
# Note that a signal frame has $pc pointing at the instruction
# where the signal occurred.  For something like a timer
# interrupt this means the instruction has already executed,
# thus the region starts at the instruction modifying
# __private_ss, not one instruction after.
.LEHB0:
	std %r3,-0x7000-64(%r13)	# tcbhead_t.__private_ss

	# void __morestack_unblock_signals (void)
	bl JUMP_TARGET(__morestack_unblock_signals)

# Set up for a call to the target function, located 3
# instructions after __morestack's return address.
#
	ld %r12,LINKREG_SAVE(%r29)
#if _CALL_ELF == 2
	ld %r2,R2_SAVE(%r29)
#endif
	ld %r3,PARAMREG_SAVE+0(%r29)	# restore arg regs
	ld %r4,PARAMREG_SAVE+8(%r29)
	ld %r5,PARAMREG_SAVE+16(%r29)
	ld %r6,PARAMREG_SAVE+24(%r29)
	ld %r7,PARAMREG_SAVE+32(%r29)
	ld %r8,PARAMREG_SAVE+40(%r29)
	ld %r9,PARAMREG_SAVE+48(%r29)
	addi %r0,%r12,12		# add 3 instructions
	ld %r10,PARAMREG_SAVE+56(%r29)
	ld %r11,STATIC_CHAIN_SAVE(%r29)
	cmpld %cr7,%r12,%r0		# indicate we were called
	mtctr %r0
	bctrl				# call caller!

# On return, save regs possibly used to return a value, and
# possibly trashed by calls to __morestack_block_signals,
# __generic_releasestack and __morestack_unblock_signals.
# Assume those calls don't use vector or floating point regs.
	std %r3,PARAMREG_SAVE+0(%r29)
	std %r4,PARAMREG_SAVE+8(%r29)
	std %r5,PARAMREG_SAVE+16(%r29)
	std %r6,PARAMREG_SAVE+24(%r29)
#if _CALL_ELF == 2
	std %r7,PARAMREG_SAVE+32(%r29)
	std %r8,PARAMREG_SAVE+40(%r29)
	std %r9,PARAMREG_SAVE+48(%r29)
	std %r10,PARAMREG_SAVE+56(%r29)
#endif

#if _CALL_ELF == 2 && !defined __PCREL__
# r2 was restored for calling back into our caller.  Set it up again.
	bcl 20,31,1f
1:
	mflr %r12
	addis %r2,%r12,.TOC.-1b@ha
	addi %r2,%r2,.TOC.-1b@l
#endif

	bl JUMP_TARGET(__morestack_block_signals)

	# void *__generic_releasestack (size_t *pavailable)
	addi %r3,%r29,NEWSTACKSIZE_SAVE
	bl JUMP_TARGET(__generic_releasestack)

# Reset __private_ss stack guard to value for old stack
	ld %r12,NEWSTACKSIZE_SAVE(%r29)
	addi %r3,%r3,BACKOFF
	sub %r3,%r3,%r12
.LEHE0:
	std %r3,-0x7000-64(%r13)	# tcbhead_t.__private_ss

# Use old stack again.  This must happen before signals are unblocked:
# a signal handler could get the segment that we have just released.
	addi %r1,%r29,-MORESTACK_FRAMESIZE

	bl JUMP_TARGET(__morestack_unblock_signals)

# Restore return value regs, and return.
	mr %r1,%r29
	ld %r0,LINKREG_SAVE(%r29)
	mtlr %r0
#if _CALL_ELF == 2
	ld %r2,R2_SAVE(%r29)
#endif
	ld %r3,PARAMREG_SAVE+0(%r29)
	ld %r4,PARAMREG_SAVE+8(%r29)
	ld %r5,PARAMREG_SAVE+16(%r29)
	ld %r6,PARAMREG_SAVE+24(%r29)
#if _CALL_ELF == 2
	ld %r7,PARAMREG_SAVE+32(%r29)
	ld %r8,PARAMREG_SAVE+40(%r29)
	ld %r9,PARAMREG_SAVE+48(%r29)
	ld %r10,PARAMREG_SAVE+56(%r29)
#endif
	ld %r29,R29_SAVE(%r29)
	.cfi_def_cfa_register %r1
	blr

# This is the cleanup code called by the stack unwinder when
# unwinding through code between .LEHB0 and .LEHE0 above.
cleanup:
	.cfi_def_cfa_register %r29
	std %r3,PARAMREG_SAVE(%r29)	# Save exception header
#if _CALL_ELF == 2 && !defined __PCREL__
# If our caller is pcrel code, the unwinder cannot restore r2, which can
# still be the one of another library.  Set it up again.
	bcl 20,31,1f
1:
	mflr %r12
	addis %r2,%r12,.TOC.-1b@ha
	addi %r2,%r2,.TOC.-1b@l
#endif
	bl JUMP_TARGET(__morestack_block_signals)

	# size_t __generic_findstack (void *stack)
	mr %r3,%r29
	bl JUMP_TARGET(__generic_findstack)
	sub %r3,%r29,%r3
	addi %r3,%r3,BACKOFF
	std %r3,-0x7000-64(%r13)	# tcbhead_t.__private_ss

# Continue on the old stack.  The next function that needs a new stack
# segment gets the one that we have just left, while the unwinder still
# runs.
	addi %r1,%r29,-MORESTACK_FRAMESIZE

	bl JUMP_TARGET(__morestack_unblock_signals)

	ld %r3,PARAMREG_SAVE(%r29)
	bl JUMP_TARGET(_Unwind_Resume)
#ifndef __PCREL__
	nop
#endif
	.cfi_endproc
	SIZE (__morestack)


	.section .gcc_except_table,"a",@progbits
	.p2align 2
.LLSDA1:
	.byte	0xff	# @LPStart format (omit)
	.byte	0xff	# @TType format (omit)
	.byte	0x1	# call-site format (uleb128)
	.uleb128 .LLSDACSE1-.LLSDACSB1	# Call-site table length
.LLSDACSB1:
	.uleb128 .LEHB0-.LFB1	# region 0 start
	.uleb128 .LEHE0-.LEHB0	# length
	.uleb128 cleanup-.LFB1	# landing pad
	.uleb128 0		# no action, ie. a cleanup
.LLSDACSE1:


#ifdef __PIC__
# Build a position independent reference to the personality function.
	.hidden DW.ref.__gcc_personality_v0
	.weak DW.ref.__gcc_personality_v0
	.section .data.DW.ref.__gcc_personality_v0,"awG",@progbits,DW.ref.__gcc_personality_v0,comdat
	.p2align 3
DW.ref.__gcc_personality_v0:
	.quad __gcc_personality_v0
	.type DW.ref.__gcc_personality_v0, @object
	.size DW.ref.__gcc_personality_v0, 8
#endif


	.text
# Initialize the stack guard when the program starts or when a
# new thread starts.  This is called from a constructor.
# void __stack_split_initialize (void)
ENTRY(__stack_split_initialize)
	.cfi_startproc
	addi %r3,%r1,-0x4000		# We should have at least 16K.
	std %r3,-0x7000-64(%r13)	# tcbhead_t.__private_ss
	# void __generic_morestack_set_initial_sp (void *sp, size_t len)
	mr %r3,%r1
	li %r4, 0x4000
	b JUMP_TARGET(__generic_morestack_set_initial_sp)
# The lack of .cfi_endproc here is deliberate.  This function and the
# following ones can all use the default FDE.
	SIZE (__stack_split_initialize)


# Return current __private_ss
# void *__morestack_get_guard (void)
ENTRY0(__morestack_get_guard)
	ld %r3,-0x7000-64(%r13)		# tcbhead_t.__private_ss
	blr
	SIZE (__morestack_get_guard)


# Set __private_ss
# void __morestack_set_guard (void *ptr)
ENTRY0(__morestack_set_guard)
	std %r3,-0x7000-64(%r13)	# tcbhead_t.__private_ss
	blr
	SIZE (__morestack_set_guard)


# Return the stack guard value for given stack
# void *__morestack_make_guard (void *stack, size_t size)
ENTRY0(__morestack_make_guard)
	sub %r3,%r3,%r4
	addi %r3,%r3,BACKOFF
	blr
	.cfi_endproc
	SIZE (__morestack_make_guard)


# Make __stack_split_initialize a high priority constructor.
#if HAVE_INITFINI_ARRAY_SUPPORT
	.section .init_array.00000,"aw",@init_array
#else
	.section .ctors.65535,"aw",@progbits
#endif
	.p2align 3
	.quad __stack_split_initialize
	.quad __morestack_load_mmap

#else /* !__powerpc64__ */

# The 32-bit System V ABI.

# The size of the frame header: back chain and LR save word, rounded up
# to the stack alignment.
#define PARAMS 16

# The frame of __morestack on the old stack.  The offsets are relative
# to %r29, which contains the stack pointer of our caller.  The general
# registers are at the top: __splitstack_find knows their size.
#define PARAMREG_SAVE		-64
#define STATIC_CHAIN_SAVE	-32
#define R29_SAVE		-28
#define R30_SAVE		-24
#define LINKREG_SAVE		-20
#define NEWSTACKSIZE_SAVE	-16
#define CR_SAVE			-12
#define FPREG_SAVE		-128
#ifdef __ALTIVEC__
#define VRREG_SAVE		-320
#define MORESTACK_FRAMESIZE	(320+PARAMS)
#else
#define MORESTACK_FRAMESIZE	(128+PARAMS)
#endif

# Excess space needed to call ld.so resolver for lazy plt
# resolution, and for the C++ runtime, which has no split stacks: a
# function can throw an exception close to the end of its stack, and no
# linker gives it more.  Rethrowing an exception needs the most, about
# 5300 bytes.
#define BACKOFF 6144

# tcbhead_t.__private_ss
#define PRIVATE_SS -0x7000-32(%r2)

#define FUNC(name)					\
	.global name;					\
	.hidden	name;					\
	.type name,@function;				\
name##:

#define SIZE(name) .size name, .-name

# Save or restore the registers for arguments and results.  Unlike the
# general registers, the functions in C that we call may not change the
# others, but they can: GCC uses them to copy memory.
#define FOR_PARAMREGS(insn)				\
	insn %r3,PARAMREG_SAVE+0(%r29);			\
	insn %r4,PARAMREG_SAVE+4(%r29);			\
	insn %r5,PARAMREG_SAVE+8(%r29);			\
	insn %r6,PARAMREG_SAVE+12(%r29);		\
	insn %r7,PARAMREG_SAVE+16(%r29);		\
	insn %r8,PARAMREG_SAVE+20(%r29);		\
	insn %r9,PARAMREG_SAVE+24(%r29);		\
	insn %r10,PARAMREG_SAVE+28(%r29)

#ifdef _SOFT_FLOAT
#define FOR_FPREGS(insn)
#else
#define FOR_FPREGS(insn)				\
	insn %f1,FPREG_SAVE+0(%r29);			\
	insn %f2,FPREG_SAVE+8(%r29);			\
	insn %f3,FPREG_SAVE+16(%r29);			\
	insn %f4,FPREG_SAVE+24(%r29);			\
	insn %f5,FPREG_SAVE+32(%r29);			\
	insn %f6,FPREG_SAVE+40(%r29);			\
	insn %f7,FPREG_SAVE+48(%r29);			\
	insn %f8,FPREG_SAVE+56(%r29)
#endif

# This changes %r0.
#ifdef __ALTIVEC__
#define ONE_VRREG(insn, n)				\
	li %r0,VRREG_SAVE+16*(n-2);			\
	insn %v##n,%r29,%r0
#define FOR_VRREGS(insn)				\
	ONE_VRREG(insn, 2);				\
	ONE_VRREG(insn, 3);				\
	ONE_VRREG(insn, 4);				\
	ONE_VRREG(insn, 5);				\
	ONE_VRREG(insn, 6);				\
	ONE_VRREG(insn, 7);				\
	ONE_VRREG(insn, 8);				\
	ONE_VRREG(insn, 9);				\
	ONE_VRREG(insn, 10);				\
	ONE_VRREG(insn, 11);				\
	ONE_VRREG(insn, 12);				\
	ONE_VRREG(insn, 13)
#else
#define ONE_VRREG(insn, n)
#define FOR_VRREGS(insn)
#endif

	.text
# This function is called with non-standard calling conventions.
# On entry, r12 is the requested stack pointer.  The split-stack
# prologue that calls __morestack looks like
#	lwz %r0,-0x7000-32(%r2)
#	addis %r12,%r1,-allocate@ha
#	addi %r12,%r12,-allocate@l
#	cmplw %cr7,%r12,%r0
#	bge+ %cr7,enough
#	mflr %r0
#	stw %r0,4(%r1)
#	bl __morestack
#	lwz %r0,4(%r1)
#	mtlr %r0
#	blr
# enough:
# The normal function prologue follows here, with a small addition at
# the end to set up the arg pointer.  The arg pointer is set up with:
#	addi %r12,%r1,offset
#	bge %cr7,.+8
#	mr %r12,%r29
#
# Note that the lr save slot 4(%r1) has already been used.
# r3 thru r11 possibly contain arguments and a static chain
# pointer for the function we're calling, so must be preserved.
# cr1 tells a variadic function whether there are arguments in
# floating-point registers, so it must also be preserved.

FUNC(__morestack)
.LFB1:
	.cfi_startproc
# We use a cleanup to restore the tcbhead_t.__private_ss if
# an exception is thrown through this code.
#ifdef __PIC__
	.cfi_personality 0x9b,DW.ref.__gcc_personality_v0
	.cfi_lsda 0x1b,.LLSDA1
#else
	.cfi_personality 0x3,__gcc_personality_v0
	.cfi_lsda 0x3,.LLSDA1
#endif
# LR is already saved by the split-stack prologue code.
# We may as well have the unwinder skip over the call in the
# prologue too.
	.cfi_offset %lr,4

# This ABI has no red zone, so allocate the frame first.
	stwu %r1,-MORESTACK_FRAMESIZE(%r1)
	.cfi_def_cfa_offset MORESTACK_FRAMESIZE
	stw %r29,MORESTACK_FRAMESIZE+R29_SAVE(%r1)
	.cfi_offset %r29,R29_SAVE
	addi %r29,%r1,MORESTACK_FRAMESIZE
	.cfi_def_cfa %r29,0
# Only the cleanup code changes r30.
	stw %r30,R30_SAVE(%r29)
	.cfi_offset %r30,R30_SAVE

# Save parameter passing registers, our arguments, lr and cr.
	FOR_PARAMREGS(stw)
	FOR_FPREGS(stfd)
	FOR_VRREGS(stvx)
	mflr %r0
	stw %r11,STATIC_CHAIN_SAVE(%r29)
	stw %r0,LINKREG_SAVE(%r29)
	mfcr %r0
	sub %r12,%r29,%r12		# calculate requested stack size
	stw %r0,CR_SAVE(%r29)
	addi %r12,%r12,BACKOFF
	stw %r12,NEWSTACKSIZE_SAVE(%r29)	# new stack size

	# void __morestack_block_signals (void)
	bl __morestack_block_signals

	# void *__generic_morestack (size_t *pframe_size,
	#			     void *old_stack,
	#			     size_t param_size)
	addi %r3,%r29,NEWSTACKSIZE_SAVE
	mr %r4,%r29
	li %r5,0			# no copying from old stack
	bl __generic_morestack

# Start using new stack
	stwu %r29,-PARAMS(%r3)		# back-chain
	mr %r1,%r3

# Set __private_ss stack guard for the new stack.
	lwz %r12,NEWSTACKSIZE_SAVE(%r29)	# modified size
	addi %r3,%r3,BACKOFF
	sub %r3,%r3,%r12
# Note that a signal frame has $pc pointing at the instruction
# where the signal occurred.  For something like a timer
# interrupt this means the instruction has already executed,
# thus the region starts at the instruction modifying
# __private_ss, not one instruction after.
.LEHB0:
	stw %r3,PRIVATE_SS

	# void __morestack_unblock_signals (void)
	bl __morestack_unblock_signals

# Set up for a call to the target function, located 3
# instructions after __morestack's return address.
#
	lwz %r0,CR_SAVE(%r29)
	mtcrf 0x40,%r0
	FOR_VRREGS(lvx)
	FOR_FPREGS(lfd)
	FOR_PARAMREGS(lwz)		# restore arg regs
	lwz %r11,STATIC_CHAIN_SAVE(%r29)
	lwz %r12,LINKREG_SAVE(%r29)
	addi %r0,%r12,12		# add 3 instructions
	cmplw %cr7,%r12,%r0		# indicate we were called
	mtctr %r0
	bctrl				# call caller!

# On return, save regs possibly used to return a value, and
# possibly trashed by calls to __morestack_block_signals,
# __generic_releasestack and __morestack_unblock_signals.
	FOR_PARAMREGS(stw)
	FOR_FPREGS(stfd)
	ONE_VRREG(stvx, 2)

	bl __morestack_block_signals

	# void *__generic_releasestack (size_t *pavailable)
	addi %r3,%r29,NEWSTACKSIZE_SAVE
	bl __generic_releasestack

# Reset __private_ss stack guard to value for old stack
	lwz %r12,NEWSTACKSIZE_SAVE(%r29)
	addi %r3,%r3,BACKOFF
	sub %r3,%r3,%r12
.LEHE0:
	stw %r3,PRIVATE_SS

# Use old stack again.  This must happen before signals are unblocked:
# a signal handler could get the segment that we have just released.
	addi %r1,%r29,-MORESTACK_FRAMESIZE

	bl __morestack_unblock_signals

# Restore return value regs, and return.
	lwz %r0,LINKREG_SAVE(%r29)
	mtlr %r0
	ONE_VRREG(lvx, 2)
	FOR_FPREGS(lfd)
	FOR_PARAMREGS(lwz)
	lwz %r29,R29_SAVE(%r29)
	.cfi_remember_state
	.cfi_restore %r29
	.cfi_restore %r30
	.cfi_def_cfa %r1,MORESTACK_FRAMESIZE
	addi %r1,%r1,MORESTACK_FRAMESIZE
	.cfi_def_cfa_offset 0
	blr

# This is the cleanup code called by the stack unwinder when
# unwinding through code between .LEHB0 and .LEHE0 above.
cleanup:
	.cfi_restore_state
	stw %r3,PARAMREG_SAVE(%r29)	# Save exception header
	bl __morestack_block_signals

	# size_t __generic_findstack (void *stack)
	mr %r3,%r29
	bl __generic_findstack
	sub %r3,%r29,%r3
	addi %r3,%r3,BACKOFF
	stw %r3,PRIVATE_SS

# Continue on the old stack.  The next function that needs a new stack
# segment gets the one that we have just left, while the unwinder still
# runs.
	addi %r1,%r29,-MORESTACK_FRAMESIZE

	bl __morestack_unblock_signals

	lwz %r3,PARAMREG_SAVE(%r29)
#ifdef __PIC__
# A call through the PLT needs the address of the GOT in r30.
	bcl 20,31,1f
1:
	mflr %r30
	addis %r30,%r30,_GLOBAL_OFFSET_TABLE_-1b@ha
	addi %r30,%r30,_GLOBAL_OFFSET_TABLE_-1b@l
	bl _Unwind_Resume@plt
#else
	bl _Unwind_Resume
#endif
	.cfi_endproc
	SIZE (__morestack)


	.section .gcc_except_table,"a",@progbits
	.p2align 2
.LLSDA1:
	.byte	0xff	# @LPStart format (omit)
	.byte	0xff	# @TType format (omit)
	.byte	0x1	# call-site format (uleb128)
	.uleb128 .LLSDACSE1-.LLSDACSB1	# Call-site table length
.LLSDACSB1:
	.uleb128 .LEHB0-.LFB1	# region 0 start
	.uleb128 .LEHE0-.LEHB0	# length
	.uleb128 cleanup-.LFB1	# landing pad
	.uleb128 0		# no action, ie. a cleanup
.LLSDACSE1:


#ifdef __PIC__
# Build a position independent reference to the personality function.
	.hidden DW.ref.__gcc_personality_v0
	.weak DW.ref.__gcc_personality_v0
	.section .data.DW.ref.__gcc_personality_v0,"awG",@progbits,DW.ref.__gcc_personality_v0,comdat
	.p2align 2
DW.ref.__gcc_personality_v0:
	.long __gcc_personality_v0
	.type DW.ref.__gcc_personality_v0, @object
	.size DW.ref.__gcc_personality_v0, 4
#endif


	.text
# Initialize the stack guard when the program starts or when a
# new thread starts.  This is called from a constructor.
# void __stack_split_initialize (void)
FUNC(__stack_split_initialize)
	.cfi_startproc
	addi %r3,%r1,-0x4000		# We should have at least 16K.
	stw %r3,PRIVATE_SS
	# void __generic_morestack_set_initial_sp (void *sp, size_t len)
	mr %r3,%r1
	li %r4,0x4000
	b __generic_morestack_set_initial_sp
# The lack of .cfi_endproc here is deliberate.  This function and the
# following ones can all use the default FDE.
	SIZE (__stack_split_initialize)


# Return current __private_ss
# void *__morestack_get_guard (void)
FUNC(__morestack_get_guard)
	lwz %r3,PRIVATE_SS
	blr
	SIZE (__morestack_get_guard)


# Set __private_ss
# void __morestack_set_guard (void *ptr)
FUNC(__morestack_set_guard)
	stw %r3,PRIVATE_SS
	blr
	SIZE (__morestack_set_guard)


# Return the stack guard value for given stack
# void *__morestack_make_guard (void *stack, size_t size)
FUNC(__morestack_make_guard)
	sub %r3,%r3,%r4
	addi %r3,%r3,BACKOFF
	blr
	.cfi_endproc
	SIZE (__morestack_make_guard)


# Make __stack_split_initialize a high priority constructor.
#if HAVE_INITFINI_ARRAY_SUPPORT
	.section .init_array.00000,"aw",@init_array
#else
	.section .ctors.65535,"aw",@progbits
#endif
	.p2align 2
	.long __stack_split_initialize
	.long __morestack_load_mmap
#endif /* !__powerpc64__ */

	.section .note.GNU-stack,"",@progbits
	.section .note.GNU-split-stack,"",@progbits
	.section .note.GNU-no-split-stack,"",@progbits
