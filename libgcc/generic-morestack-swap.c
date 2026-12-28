/* Library support for -fsplit-stack: changing the split stack context.  */
/* Copyright (C) 2026 Free Software Foundation, Inc.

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

#include "tconfig.h"
#include "tsystem.h"
#include "coretypes.h"
#include "tm.h"
#include "libgcc_tm.h"

/* See generic-morestack.c.  */

#ifndef inhibit_libc

#include <string.h>

#include "generic-morestack.h"

/* Not all multilibs support split stacks.  */

#ifdef STACK_GUARD_VALUE

extern void
__splitstack_swapcontext (void *from[10], void *to[10])
  __attribute__ ((no_split_stack, visibility ("default")));

/* The offsets of the variables from the thread pointer are constant while
   the program runs, which makes the function a lot faster.  But a shared
   library that contains it needs room in the static TLS block, which may
   not be there when the library is loaded with dlopen.  This is why the
   function has its own object file.  */

extern __thread struct stack_segment *__morestack_segments
  __attribute__ ((tls_model ("initial-exec")));
extern __thread struct stack_segment *__morestack_current_segment
  __attribute__ ((tls_model ("initial-exec")));
extern __thread struct initial_sp __morestack_initial_sp
  __attribute__ ((tls_model ("initial-exec")));

/* Save the current split stack context in FROM and make TO the current
   one.  This is __splitstack_getcontext for FROM followed by
   __splitstack_setcontext for TO, but FROM is not good for
   __splitstack_find_context.  It must be called immediately before the
   stack pointer is changed from the stack of FROM to the stack of TO.
   The caller may not call any other function in between, because the
   stack guard is that of TO already.  */

void
__splitstack_swapcontext (void *from[NUMBER_OFFSETS],
			  void *to[NUMBER_OFFSETS])
{
  struct initial_sp *initial = &__morestack_initial_sp;
  struct stack_segment *segments = __morestack_segments;
  struct stack_segment *current = __morestack_current_segment;

  __morestack_segments = (struct stack_segment *) to[MORESTACK_SEGMENTS];
  __morestack_current_segment = (struct stack_segment *) to[CURRENT_SEGMENT];
  from[MORESTACK_SEGMENTS] = (void *) segments;
  from[CURRENT_SEGMENT] = (void *) current;

  /* The first two members, which are INITIAL_SP and INITIAL_SP_LEN.  */
  memcpy (&from[INITIAL_SP], initial, 2 * sizeof (void *));
  memcpy (initial, &to[INITIAL_SP], 2 * sizeof (void *));

  from[BLOCK_SIGNALS] = (void *) initial->dont_block_signals;
  initial->dont_block_signals = (uintptr_type) to[BLOCK_SIGNALS];

  from[STACK_GUARD] = STACK_GUARD_VALUE;
  STACK_GUARD_VALUE = to[STACK_GUARD];
}

/* This function is called whenever a program switches between
   stacks, and uses nearly no stack space.  Tell the linker that it is
   split-stack code: it makes functions that call other code ask
   for a lot of stack space every time they are entered.  The section
   type is not written as @progbits, because @ starts a comment on
   Arm.  */

__asm__ (".section .note.GNU-split-stack,\"\",%progbits\n"
	 "\t.section .note.GNU-no-split-stack,\"\",%progbits\n"
	 "\t.text");

#endif /* defined (STACK_GUARD_VALUE) */
#endif /* !defined (inhibit_libc) */
