/* Common hooks for SPARC.
   Copyright (C) 1987-2026 Free Software Foundation, Inc.

This file is part of GCC.

GCC is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 3, or (at your option)
any later version.

GCC is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with GCC; see the file COPYING3.  If not see
<http://www.gnu.org/licenses/>.  */

#include "config.h"
#include "system.h"
#include "coretypes.h"
#include "diagnostic-core.h"
#include "tm.h"
#include "common/common-target.h"
#include "common/common-target-def.h"

/* Implement TARGET_OPTION_OPTIMIZATION_TABLE.  */
static const struct default_options sparc_option_optimization_table[] =
  {
    /* Enable redundant extension instructions removal at -O2 and higher.  */
    { OPT_LEVELS_2_PLUS, OPT_free, NULL, 1 },
#if TARGET_DEFAULT_ASYNC_UNWIND_TABLES == 1
    { OPT_LEVELS_ALL, OPT_fasynchronous_unwind_tables, NULL, 1 },
    { OPT_LEVELS_ALL, OPT_funwind_tables, NULL, 1 },
#endif
    { OPT_LEVELS_NONE, 0, NULL, 0 }
  };

/* -fsplit-stack uses bytes in the TCB that glibc does not use since version
   2.20.  __morestack expects the standard 64-bit ABI.  Its %fp is %sp of the
   previous register window.  With -mflat, the function on the new stack has no
   window of its own.  It would change this register, so that the previous
   window would be saved at the wrong place.  */

static bool
sparc_supports_split_stack (bool report,
			    struct gcc_options *opts ATTRIBUTE_UNUSED)
{
#ifndef TARGET_GLIBC_MAJOR
#define TARGET_GLIBC_MAJOR 0
#endif
#ifndef TARGET_GLIBC_MINOR
#define TARGET_GLIBC_MINOR 0
#endif
#ifdef TARGET_THREAD_SPLIT_STACK_OFFSET
  if (OPTION_GLIBC_P (opts)
      && TARGET_GLIBC_MAJOR * 1000 + TARGET_GLIBC_MINOR >= 2020
      && TARGET_64BIT_P (opts->x_target_flags)
      && TARGET_STACK_BIAS_P (opts->x_target_flags)
      && !TARGET_FLAT_P (opts->x_target_flags))
    return true;
#endif

  if (report)
    error ("%<-fsplit-stack%> currently only supported on GNU/Linux with the 64-bit ABI, register windows and glibc-2.20 or later");
  return false;
}

#undef TARGET_DEFAULT_TARGET_FLAGS
#define TARGET_DEFAULT_TARGET_FLAGS TARGET_DEFAULT
#undef TARGET_OPTION_OPTIMIZATION_TABLE
#define TARGET_OPTION_OPTIMIZATION_TABLE sparc_option_optimization_table
#undef TARGET_SUPPORTS_SPLIT_STACK
#define TARGET_SUPPORTS_SPLIT_STACK sparc_supports_split_stack

struct gcc_targetm_common targetm_common = TARGETM_COMMON_INITIALIZER;
