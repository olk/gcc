/* Library support for -fsplit-stack.  */
/* Copyright (C) 2009-2026 Free Software Foundation, Inc.
   Contributed by Ian Lance Taylor <iant@google.com>.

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

/* This is a libgcc internal header file for functions and data shared
   between generic-morestack.c, generic-morestack-context.c,
   generic-morestack-swap.c and generic-morestack-thread.c.  The latter
   file is only used when linking with the pthread library.  */

#include <signal.h>
#include <stddef.h>

typedef unsigned uintptr_type __attribute__ ((mode (pointer)));

/* The stack segment structure, defined in generic-morestack.c.  */

struct stack_segment;

/* This structure holds the (approximate) initial stack pointer and
   size for the system supplied stack for a thread.  This is set when
   the thread is created.  We also store a sigset_t here to hold the
   signal mask while splitting the stack, since we don't want to store
   that on the stack.  */

struct initial_sp
{
  /* The initial stack pointer.  */
  void *sp;
  /* The stack length.  */
  size_t len;
  /* A signal mask, put here so that the thread can use it without
     needing stack space.  */
  sigset_t mask;
  /* Non-zero if we should not block signals.  This is a reversed flag
     so that the default zero value is the safe value.  The type is
     uintptr_type because it replaced one of the void * pointers in
     extra.  */
  uintptr_type dont_block_signals;
  /* Some extra space for later extensibility.  */
  void *extra[4];
};

/* The variables of a thread, defined in generic-morestack.c.  */

extern __thread struct stack_segment *__morestack_segments;
extern __thread struct stack_segment *__morestack_current_segment;
extern __thread struct initial_sp __morestack_initial_sp;

/* The stack guard, which __morestack_get_guard and __morestack_set_guard
   access.  This avoids the calls.  Some multilibs of a target may not
   support split stacks.  This macro is not defined for them, and the files
   that include this header are empty.  */

#if defined __x86_64__ && defined __LP64__
#define STACK_GUARD_VALUE (*(void *__seg_fs *) 0x70)
#elif defined __x86_64__
#define STACK_GUARD_VALUE (*(void *__seg_fs *) 0x40)
#elif defined __i386__
#define STACK_GUARD_VALUE (*(void *__seg_gs *) 0x30)
#elif defined __powerpc64__
register char *thread_pointer __asm__ ("r13");
#define STACK_GUARD_VALUE (*(void **) (thread_pointer - 0x7040))
#elif defined __powerpc__
register char *thread_pointer __asm__ ("r2");
#define STACK_GUARD_VALUE (*(void **) (thread_pointer - 0x7020))
#elif defined __s390x__
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () + 0x38))
#elif defined __aarch64__ && defined __LP64__
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () + 8))
#elif defined __alpha__
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () + 8))
#elif defined __arm__
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () + 4))
#elif defined __loongarch_lp64
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () - 8))
#elif defined __mips__ && _MIPS_SIM == _ABI64
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () - 0x7008))
#elif defined __mips__ && _MIPS_SIM == _ABIO32
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () - 0x7004))
#elif defined __riscv && !defined __riscv_32e && !defined __riscv_64e
#define STACK_GUARD_VALUE \
  (*(void **) ((char *) __builtin_thread_pointer () - __SIZEOF_POINTER__))
#elif defined __sparc__ && defined __arch64__
/* The linker insists on the name that glibc uses for this register.  */
register char *__thread_self __asm__ ("g7");
#define STACK_GUARD_VALUE (*(void **) (__thread_self + 0x38))
#endif

/* The offsets into the arrays used by __splitstack_getcontext and
   __splitstack_setcontext.  */

enum __splitstack_context_offsets
{
  MORESTACK_SEGMENTS = 0,
  CURRENT_SEGMENT = 1,
  CURRENT_STACK = 2,
  STACK_GUARD = 3,
  INITIAL_SP = 4,
  INITIAL_SP_LEN = 5,
  BLOCK_SIGNALS = 6,

  NUMBER_OFFSETS = 10
};

/* These functions must be defined by the processor specific code.  */

extern void *__morestack_get_guard (void)
  __attribute__ ((no_split_stack, visibility ("hidden")));

extern void __morestack_set_guard (void *)
  __attribute__ ((no_split_stack, visibility ("hidden")));

extern void *__morestack_make_guard (void *, size_t)
  __attribute__ ((no_split_stack, visibility ("hidden")));

/* Print the string MSG/LEN, the errno number ERR, and a newline on
   stderr, without using printf.  Then crash.  */

extern void __morestack_fail (const char *msg, size_t len, int err)
  __attribute__ ((noreturn, visibility ("hidden")));

/* Release stack segments.  */

extern struct dynamic_allocation_blocks *
  __morestack_release_segments (struct stack_segment **, int)
  __attribute__ ((visibility ("hidden")));

/* Store the stack information in a processor dependent manner.  */

extern void __stack_split_initialize (void)
  __attribute__ ((visibility ("hidden")));
