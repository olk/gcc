// { dg-do run { target c++20 } }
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

// The stacks of fibers and the objects on them.

#include <experimental/fiber_context>
#include <array>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <testsuite_hooks.h>

#ifdef __linux__
# include <unistd.h>
#endif

using std::experimental::fiber_context;

constexpr std::size_t size = 64 * 1024;
alignas(16) std::byte memory[size];

int order;

struct Entry
{
  int* destroyed;

  explicit Entry(int* p) : destroyed(p) { }
  Entry(Entry&& e) : destroyed(e.destroyed) { e.destroyed = nullptr; }

  ~Entry()
  {
    if (destroyed)
      *destroyed = ++order;
  }

  fiber_context
  operator()(fiber_context&& f)
  { return std::move(f); }
};

// The function is destroyed, then the deleter is called once with the stack.
void
test_deleter()
{
  int destroyed = 0, deleted = 0, calls = 0;
  std::span<std::byte> passed;
  // The stack needs no alignment.
  std::span<std::byte> stack(memory + 1, size - 2);
  fiber_context f(Entry(&destroyed), stack,
		  [&, p = std::make_unique<int>()](std::span<std::byte> s) {
		    deleted = ++order;
		    ++calls;
		    passed = s;
		  });
  VERIFY( f.can_resume() );
  VERIFY( calls == 0 );
  f = std::move(f).resume();
  VERIFY( f.empty() );
  VERIFY( calls == 1 );
  VERIFY( destroyed == 1 );
  VERIFY( deleted == 2 );
  VERIFY( passed.data() == stack.data() && passed.size() == stack.size() );
}

void
test_short_stack()
{
  int calls = 0;
  auto entry = [](fiber_context&& f) { return std::move(f); };
  auto deleter = [&](std::span<std::byte>) { ++calls; };
  for (std::size_t n : { 0, 1, 64, 1024, 8192 })
    try
      {
	fiber_context f(entry, std::span<std::byte>(memory, n), deleter);
	VERIFY( false );
      }
    catch (const std::length_error&)
      { }
  VERIFY( calls == 0 );
}

struct ThrowingCopy
{
  ThrowingCopy() = default;
  ThrowingCopy(const ThrowingCopy&) { throw 42; }

  fiber_context
  operator()(fiber_context&& f)
  { return std::move(f); }
};

// The stack stays with the caller if the constructor throws.
void
test_throwing_copy()
{
  ThrowingCopy entry;
  int thrown = 0;
  try { fiber_context f(entry); }
  catch (int i) { thrown += i; }

  struct Deleter
  {
    int* calls;
    bool moved = false;
    explicit Deleter(int* p) : calls(p) { }
    Deleter(Deleter&& d) : calls(d.calls) { d.moved = true; }
    void operator()(std::span<std::byte>) { ++*calls; }
  };
  int calls = 0;
  Deleter deleter(&calls);
  try { fiber_context f(entry, memory, std::move(deleter)); }
  catch (int i) { thrown += i; }
  VERIFY( thrown == 84 );
  VERIFY( calls == 0 );
  VERIFY( !deleter.moved );
}

template<std::size_t N>
struct Large
{
  std::array<char, N> data;
  int& result;

  explicit Large(int& i) : data(), result(i) { data.back() = 42; }

  fiber_context
  operator()(fiber_context&& f)
  {
    char buffer[4096];
    std::memcpy(buffer, data.data() + N - sizeof(buffer), sizeof(buffer));
    result = buffer[4095];
    return std::move(f);
  }
};

// The default stack has room for large functions.
template<std::size_t N>
void
test_large()
{
  int result = 0;
  auto entry = std::make_unique<Large<N>>(result);
  fiber_context f(*entry);
  f = std::move(f).resume();
  VERIFY( f.empty() );
  VERIFY( result == 42 );
}

struct alignas(128) Aligned
{
  bool& result;

  fiber_context
  operator()(fiber_context&& f)
  {
    alignas(64) char c;
    asm ("" : : "r" (&c) : "memory");
    result = reinterpret_cast<__UINTPTR_TYPE__>(this) % 128 == 0
	       && reinterpret_cast<__UINTPTR_TYPE__>(&c) % 64 == 0;
    return std::move(f);
  }
};

void
test_aligned()
{
  bool result = false;
  fiber_context f(Aligned{result});
  f = std::move(f).resume();
  VERIFY( result );
}

[[gnu::noinline]]
int
use_stack(int n)
{
  char c[1024];
  std::memset(c, n, sizeof(c));
  asm ("" : : "r" (c) : "memory");
  return n ? use_stack(n - 1) + (c[1023] == char(n)) : 0;
}

std::size_t
address_space()
{
  unsigned long pages = 0;
#ifdef __linux__
  if (std::FILE* f = std::fopen("/proc/self/statm", "r"))
    {
      if (std::fscanf(f, "%lu", &pages) != 1)
	pages = 0;
      std::fclose(f);
    }
  pages *= sysconf(_SC_PAGESIZE);
#endif
  return pages;
}

// The library releases the default stacks.
void
test_release()
{
  auto run = [] {
    int n = 0;
    fiber_context f([&](fiber_context&& c) {
      n = use_stack(32);
      return std::move(c);
    });
    f = std::move(f).resume();
    VERIFY( n == 32 );
    // Another one is not started.
    fiber_context g([&](fiber_context&& c) { return std::move(c); });
    unwind(std::move(g));
    VERIFY( g.empty() );
  };
  run();
  std::size_t before = address_space();
  for (int i = 0; i < 1024; ++i)
    run();
  // Stacks that are not released would take 128 MiB or more.
  VERIFY( address_space() < before + 32 * 1024 * 1024 );
}

int
main()
{
  test_deleter();
  test_short_stack();
  test_throwing_copy();
  test_large<4096>();
  test_large<256 * 1024>();
  test_aligned();
  test_release();
}
