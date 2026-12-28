// Support for <experimental/fiber_context> -*- C++ -*-

// Copyright (C) 2026 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

#include <experimental/fiber_context>

#if __cpp_lib_experimental_fiber_context

#include "unwind-cxx.h"
#include <bits/new_throw.h>

#ifdef _GLIBCXX_HAVE_SYS_MMAN_H
# include <sys/mman.h>
# include <unistd.h>
# ifndef MAP_ANONYMOUS
#  define MAP_ANONYMOUS MAP_ANON
# endif
# ifndef MAP_STACK
#  define MAP_STACK 0
# endif
#endif

#if (defined __x86_64__ || defined __i386__ || defined __aarch64__) \
      && !defined __APPLE__
# define SHADOW_STACK 1
# include <bits/functexcept.h>
# include <system_error>
# ifdef __linux__
#  include <sys/syscall.h>
# endif
#endif

namespace std _GLIBCXX_VISIBILITY(default)
{
_GLIBCXX_BEGIN_NAMESPACE_VERSION
namespace experimental::inline concurrency_v2
{
namespace __fiber
{
  // The header accesses the exceptions of a thread.
  static_assert(sizeof(_Eh_globals) == sizeof(__cxxabiv1::__cxa_eh_globals));
  static_assert(__builtin_offsetof(_Eh_globals, _M_caught)
		  == __builtin_offsetof(__cxxabiv1::__cxa_eh_globals,
					caughtExceptions));
  static_assert(__builtin_offsetof(_Eh_globals, _M_uncaught)
		  == __builtin_offsetof(__cxxabiv1::__cxa_eh_globals,
					uncaughtExceptions));
#ifdef __ARM_EABI_UNWINDER__
  static_assert(__builtin_offsetof(_Eh_globals, _M_propagating)
		  == __builtin_offsetof(__cxxabiv1::__cxa_eh_globals,
					propagatingExceptions));
#endif
} // namespace __fiber

namespace __fiber_support
{
#ifdef _GLIBCXX_HAVE_SYS_MMAN_H
namespace
{
  size_t
  page_size() noexcept
  {
    static const size_t size = ::sysconf(_SC_PAGESIZE);
    return size;
  }
}

  span<byte>
  __allocate_stack(size_t n)
  {
    const size_t page = page_size();
    n = (n + page - 1) & -page;
    // The kernel takes the pages from the system when they are used.
    void* p = ::mmap(nullptr, page + n, PROT_READ | PROT_WRITE,
		     MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);
    if (p == MAP_FAILED)
      std::__throw_bad_alloc();
    // The fiber gets no signal from an access to the page below the stack if
    // this fails, but it can run.
    (void) ::mprotect(p, page, PROT_NONE);
    return { static_cast<byte*>(p) + page, n };
  }

  void
  __release_stack(span<byte> stack) noexcept
  {
    const size_t page = page_size();
    ::munmap(stack.data() - page, stack.size() + page);
  }
#else
  span<byte>
  __allocate_stack(size_t n)
  { return { static_cast<byte*>(::operator new(n)), n }; }

  void
  __release_stack(span<byte> stack) noexcept
  { ::operator delete(stack.data()); }
#endif

#ifdef SHADOW_STACK
  // Shadow stacks: control-flow enforcement technology (CET) on x86, guarded
  // control stack (GCS) on AArch64.

namespace
{
  // Whether the calls of this thread are recorded on a shadow stack.
  bool
  shadow_stack_active() noexcept
  {
#if defined __x86_64__
    // Without a shadow stack, the instruction does nothing.
    unsigned long long ssp = 0;
    asm ("rdsspq %0" : "+r" (ssp));
    return ssp != 0;
#elif defined __i386__
    unsigned ssp = 0;
    asm ("rdsspd %0" : "+r" (ssp));
    return ssp != 0;
#else
    // The bit for GCS is cleared if it is active.
    return __builtin_aarch64_chkfeat(1) == 0;
#endif
  }
}

  span<byte>
  __allocate_shadow_stack([[maybe_unused]] size_t n)
  {
    if (!shadow_stack_active())
      return {};
#if defined __linux__ && !defined __i386__ && !defined __ILP32__
# ifdef SYS_map_shadow_stack
    constexpr long number = SYS_map_shadow_stack;
# else
    constexpr long number = 453;
# endif
    constexpr unsigned set_token = 1;
    const size_t page = page_size();
    n = (n + page - 1) & -page;
    long p = ::syscall(number, nullptr, n, set_token);
    if (p == -1)
      std::__throw_bad_alloc();
    return { reinterpret_cast<byte*>(p), n };
#else
    // Linux has shadow stacks for 64-bit programs only.
    std::__throw_system_error(int(errc::resource_unavailable_try_again));
#endif
  }

  void
  __release_shadow_stack([[maybe_unused]] span<byte> stack) noexcept
  {
#ifdef _GLIBCXX_HAVE_SYS_MMAN_H
    ::munmap(stack.data(), stack.size());
#endif
  }
#endif // SHADOW_STACK

  // Unwinding of a stack.
  //
  // This is a forced unwind, which runs the cleanups of all frames and enters
  // the handlers for everything.

  static_assert(sizeof(_Forced_unwind::_M_exception)
		  >= sizeof(__cxxabiv1::__cxa_exception));
  static_assert(alignof(_Forced_unwind)
		  >= alignof(__cxxabiv1::__cxa_exception));

namespace
{
  // The unwinder calls this for every frame, before the frame is left.  A split
  // stack must not be extended here, because the unwinder may already have
  // set the limit of the segment that the frame is in.
  _Unwind_Reason_Code
  stop(int, _Unwind_Action, _Unwind_Exception_Class, _Unwind_Exception*,
       _Unwind_Context*, void*) __attribute__((__no_split_stack__));

  _Unwind_Reason_Code
  stop(int, _Unwind_Action actions, _Unwind_Exception_Class,
       _Unwind_Exception*, _Unwind_Context* context, void* arg)
  {
    if (!(actions & _UA_END_OF_STACK))
      return _URC_NO_REASON;

    // The return address is not null in a function without unwind information.
    if (_Unwind_GetIP(context) != 0)
      std::terminate();

    // The fiber that runs next expects to find no exceptions.
    __cxxabiv1::__cxa_eh_globals& current = *__cxxabiv1::__cxa_get_globals();
    if (current.caughtExceptions)
      std::terminate();
    current = {};

    auto unwind = static_cast<_Forced_unwind*>(arg);
    unwind->_M_end(unwind, _Unwind_GetCFA(context));
    __builtin_unreachable();
  }

  // A handler has caught the forced unwind and ended without rethrowing it.
  // The program must not continue behind the handler: unwind the function that
  // contains the handler, which is a caller of this function.
  void
  restart(_Unwind_Reason_Code, _Unwind_Exception* exc)
  {
    auto header = __cxxabiv1::__get_exception_header_from_ue(exc);
    header->handlerCount = 0;
    auto unwind = reinterpret_cast<char*>(header)
		    - __builtin_offsetof(_Forced_unwind, _M_exception);
    __force_unwind(reinterpret_cast<_Forced_unwind*>(unwind));
  }
}

  void
  __force_unwind(_Forced_unwind* unwind)
  {
    using namespace __cxxabiv1;

    // The forced unwind is not a C++ exception, but it has the header of one.
    // Its class tells this to the functions for handlers, which count how many
    // of them have caught it.  All other members are zero.
    auto header = reinterpret_cast<__cxa_exception*>(unwind->_M_exception);
    _Unwind_Exception* exc = &header->unwindHeader;
    __GXX_INIT_FIBER_UNWIND_CLASS(exc->exception_class);
    exc->exception_cleanup = restart;
    _Unwind_ForcedUnwind(exc, stop, unwind);
    // The stack cannot be unwound.
    std::terminate();
  }
} // namespace __fiber_support
} // namespace experimental::concurrency_v2
_GLIBCXX_END_NAMESPACE_VERSION
} // namespace std

#endif // __cpp_lib_experimental_fiber_context
