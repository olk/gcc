// { dg-do run { target { c++20 && split_stack } } }
// { dg-require-effective-target fiber_switch }
// { dg-require-effective-target gold_split_stack }
// { dg-options "-fsplit-stack -fuse-ld=gold -ffiber-stack-size=16KiB -lstdc++exp" }
// { dg-additional-options "-fcf-protection=none" { target i?86-*-* x86_64-*-* } }
// { dg-skip-if "gold rejects the large code model" { powerpc64le-*-* } { "-mcmodel=large" } { "" } }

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

// With -fsplit-stack, the stack that the library allocates for a fiber grows.

#include <experimental/fiber_context>
#include <new>
#include <stdlib.h>
#include <testsuite_hooks.h>

#ifdef __linux__
# include <sys/mman.h>
# include <sys/resource.h>
#endif

using std::experimental::fiber_context;
using std::experimental::unwind;

// This function of libgcc reads the environment when the program starts.
extern "C" void __morestack_load_mmap()
  __attribute__((no_split_stack, visibility("hidden")));

// Code that is compiled without -fsplit-stack uses other names, so that a
// program with both kinds cannot be linked if they exchange fibers.
static_assert(std::is_same_v<fiber_context,
			     std::experimental::concurrency_v2::__split_stack
			       ::fiber_context>);

int destroyed;

struct Object
{
  ~Object() { ++destroyed; }
};

// Call FN at the given depth of the recursion, and check that the frames are
// intact afterwards.  This function calls only code that is compiled with
// -fsplit-stack: the linker does not give it a large frame.
template<typename Fn>
[[gnu::noinline]]
int
recurse(int depth, Fn& fn)
{
  Object o;
  int a[16];
  for (int& i : a)
    i = depth;
  asm ("" : : "r" (a) : "memory");
  int result = depth ? recurse(depth - 1, fn) : fn();
  asm ("" : : "r" (a) : "memory");
  for (int i : a)
    if (i != depth)
      __builtin_trap();
  return result + 1;
}

// Several times the size of the first segment.
constexpr int deep = 4096;

// The stack grows, shrinks and grows again, and other fibers run in between.
void
test_growth()
{
  constexpr int fibers = 4, rounds = 3;
  fiber_context f[fibers];
  for (auto& x : f)
    x = fiber_context([](fiber_context&& c) {
      auto suspend = [&] {
	c = std::move(c).resume();
	return 0;
      };
      for (int i = 0; i < rounds; ++i)
	VERIFY( recurse(deep, suspend) == deep + 1 );
      return std::move(c);
    });
  // The stack of this fiber is extended, too, while the others are suspended.
  for (int i = 0; i < rounds; ++i)
    for (auto& x : f)
      {
	auto resume = [&] {
	  x = std::move(x).resume();
	  return 0;
	};
	VERIFY( recurse(i * deep / 2, resume) == i * deep / 2 + 1 );
	VERIFY( x.can_resume() );
      }
  for (auto& x : f)
    {
      x = std::move(x).resume();
      VERIFY( x.empty() );
    }
}

// The unwinder runs at any distance from the end of a segment.
void
test_exceptions()
{
  auto fail = []() -> int { throw 42; };
  for (int depth = 0; depth < 400; ++depth)
    {
      destroyed = 0;
      int caught = 0;
      fiber_context f([&](fiber_context&& c) {
	try { recurse(depth, fail); }
	catch (int i) { caught = i; }
	// The limit of the stack is right again.
	auto nothing = [] { return 0; };
	VERIFY( recurse(deep, nothing) == deep + 1 );
	return std::move(c);
      });
      f = std::move(f).resume();
      VERIFY( f.empty() );
      VERIFY( caught == 42 );
      VERIFY( destroyed == depth + 1 + deep + 1 );
    }
}

void
test_unwind()
{
  for (int depth = 0; depth < 400; ++depth)
    {
      destroyed = 0;
      fiber_context f([&](fiber_context&& c) {
	auto suspend = [&] {
	  c = std::move(c).resume();
	  return 0;
	};
	recurse(depth, suspend);
	return std::move(c);
      });
      f = std::move(f).resume();
      unwind(std::move(f));
      VERIFY( destroyed == depth + 1 );
    }
}

// A stack from the user has a fixed size.
void
test_user_stack()
{
  static std::byte stack[256 * 1024];
  int calls = 0;
  fiber_context f([&](fiber_context&& c) {
    auto check = [&] {
      char x;
      auto p = reinterpret_cast<std::byte*>(&x);
      asm ("" : "+r" (p));
      calls += p > stack && p < stack + sizeof(stack);
      c = std::move(c).resume();
      return 0;
    };
    recurse(200, check);
    return std::move(c);
  }, stack, [&](std::span<std::byte>) { ++calls; });
  f = std::move(f).resume();
  VERIFY( calls == 1 );
  auto nothing = [] { return 0; };
  VERIFY( recurse(deep, nothing) == deep + 1 );
  f = std::move(f).resume();
  VERIFY( f.empty() );
  VERIFY( calls == 2 );
}

void
test_bad_alloc()
{
#ifdef __linux__
  // An exception needs memory, too.
  try { throw 1; } catch (int) { }

  rlimit old;
  VERIFY( getrlimit(RLIMIT_AS, &old) == 0 );
  rlimit none = old;
  none.rlim_cur = 0;
  VERIFY( setrlimit(RLIMIT_AS, &none) == 0 );
  // An emulator may ignore the limit.
  bool expected = mmap(nullptr, 1 << 20, PROT_READ | PROT_WRITE,
		       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0) == MAP_FAILED;
  bool thrown = false;
  if (expected)
    {
      try { fiber_context f([](fiber_context&& c) { return std::move(c); }); }
      catch (const std::bad_alloc&) { thrown = true; }
    }
  VERIFY( setrlimit(RLIMIT_AS, &old) == 0 );
  VERIFY( thrown == expected );
#endif
}

int
main()
{
  // Ask for an inaccessible page below each stack segment.
  ::setenv("SPLIT_STACK_GUARD", "1", 1);
  __morestack_load_mmap();

  test_growth();
  test_exceptions();
  test_unwind();
  test_user_stack();
  test_bad_alloc();
}
