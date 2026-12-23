// { dg-do run { target c++20 } }
// { dg-require-effective-target fiber_switch }
// { dg-options "-g -lstdc++exp" }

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

// The backtrace of a fiber ends at its first function, before and after it has
// been suspended.

#include <experimental/fiber_context>
#include <unwind.h>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

struct Trace
{
  int frames = 0;
  // Where the first and the last frame are.
  __UINTPTR_TYPE__ low = 0, high = 0;
};

_Unwind_Reason_Code
count(_Unwind_Context* context, void* arg)
{
  auto t = static_cast<Trace*>(arg);
  if (++t->frames == 1000)
    return _URC_END_OF_STACK;
#ifdef __ARM_EABI_UNWINDER__
  t->high = _Unwind_GetGR(context, 13);
#else
  t->high = _Unwind_GetCFA(context);
#endif
  if (!t->low)
    t->low = t->high;
  return _URC_NO_REASON;
}

[[gnu::noinline]]
Trace
trace()
{
  Trace t;
  _Unwind_Backtrace(count, &t);
  // The compiler must not make this a sibling call.
  asm ("" : : : "memory");
  return t;
}

[[gnu::noinline]]
Trace
recurse(int n)
{
  Trace t = n ? recurse(n - 1) : trace();
  asm ("" : : : "memory");
  return t;
}

alignas(16) std::byte stack[256 * 1024];

void
check(const Trace& t)
{
  // All frames are on the stack of the fiber.
  auto base = reinterpret_cast<__UINTPTR_TYPE__>(stack);
  VERIFY( t.low >= base && t.low < base + sizeof(stack) );
  VERIFY( t.high >= base && t.high <= base + sizeof(stack) );
}

int
main()
{
  const int here = recurse(0).frames;
  Trace t[4];
  fiber_context f([&](fiber_context&& c) {
    t[0] = recurse(0);
    t[1] = recurse(10);
    c = std::move(c).resume();
    t[2] = recurse(0);
    t[3] = recurse(10);
    return std::move(c);
  }, stack, [](std::span<std::byte>) { });
  f = std::move(f).resume();
  // The fiber is resumed by a function that has more callers.
  auto resume = [&](auto& self, int n) -> void {
    if (n)
      self(self, n - 1);
    else
      f = std::move(f).resume();
    asm ("" : : : "memory");
  };
  resume(resume, 20);

  VERIFY( f.empty() );
  for (const Trace& x : t)
    check(x);
  VERIFY( t[1].frames == t[0].frames + 10 );
  VERIFY( t[2].frames == t[0].frames );
  VERIFY( t[3].frames == t[1].frames );
  VERIFY( here < 1000 );
}
