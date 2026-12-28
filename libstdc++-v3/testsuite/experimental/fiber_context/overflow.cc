// SPARC cannot save the registers of the functions that ran out of stack, and
// the program is killed before the signal is delivered.
// { dg-do run { target { c++20 && { { *-*-linux* *-*-darwin* *-*-aix* } && { ! sparc*-*-* } } } } }
// { dg-require-effective-target fiber_switch }
// { dg-options "-lstdc++exp" }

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

// You should have received a copy of the GNU General Public License along
// with this library; see the file COPYING3.  If not see
// <http://www.gnu.org/licenses/>.

// The members of fiber_context, P0876 [fiber.context.class].

// There is a guard page below the stack that the library allocates, unless it
// is a split stack, which grows.

#include <experimental/fiber_context>
#include <cstring>
#include <csignal>
#include <unistd.h>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

char signal_stack[64 * 1024];
char* highest;
char* lowest;
long page_size;

void
handler(int, siginfo_t* info, void*)
{
  // The fault is just below the last frame that was complete.  Some targets
  // (s390) give the address of the page only.
  auto addr = static_cast<char*>(info->si_addr);
  if (addr >= lowest || lowest - addr > 2 * 4096)
    _exit(1);
  // It is in the guard page, not somewhere below another stack.  The library
  // rounds the size of the stack up.
  _exit(highest - addr < __GCC_FIBER_STACK_SIZE + 2 * page_size ? 0 : 2);
}

[[gnu::noinline]]
int
recurse(int n)
{
  // Smaller than a page: the first access below the stack hits the guard page.
  char c[512];
  std::memset(c, n, sizeof(c));
  // This frame is complete now.
  asm ("" : : "r" (c) : "memory");
  lowest = c;
  asm ("" : : "r" (c) : "memory");
  return n ? recurse(n - 1) + c[0] : 0;
}

int
main()
{
  page_size = sysconf(_SC_PAGESIZE);
  stack_t stack{};
  stack.ss_sp = signal_stack;
  stack.ss_size = sizeof(signal_stack);
  VERIFY( sigaltstack(&stack, nullptr) == 0 );
  struct sigaction action{};
  action.sa_sigaction = handler;
  action.sa_flags = SA_SIGINFO | SA_ONSTACK;
  sigemptyset(&action.sa_mask);
  VERIFY( sigaction(SIGSEGV, &action, nullptr) == 0 );
  VERIFY( sigaction(SIGBUS, &action, nullptr) == 0 );

  auto overflow = [](fiber_context&& c) {
    char here;
    highest = &here;
    asm ("" : : "r" (&here) : "memory");
    recurse(__GCC_FIBER_STACK_SIZE / 256);
    return std::move(c);
  };
  // There is other memory on both sides of the stack in the middle.
  fiber_context fibers[9];
  for (fiber_context& f : fibers)
    f = fiber_context(overflow);
  fiber_context& f = fibers[4];
  f = std::move(f).resume();
#ifdef __SPLIT_STACK__
  // The stack has grown.
  VERIFY( f.empty() );
  for (fiber_context& other : fibers)
    if (other)
      std::experimental::unwind(std::move(other));
#else
  VERIFY( false );
#endif
}
