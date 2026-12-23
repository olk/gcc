// { dg-do run { target c++20 } }
// { dg-require-effective-target fiber_switch }
// { dg-options "-lstdc++exp" }
// { dg-additional-options "-pthread" { target pthread } }
// { dg-require-gthreads "" }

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

// The first thread that resumes a fiber owns it.

#include <experimental/fiber_context>
#include <atomic>
#include <thread>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

thread_local int counter = 0;

void
test_can_resume()
{
  fiber_context f([](fiber_context&& c) {
    VERIFY( c.can_resume() );
    c = std::move(c).resume();
    VERIFY( c.can_resume() );
    return std::move(c);
  });
  bool other = false;
  VERIFY( f.can_resume() );
  std::thread([&] { other = f.can_resume(); }).join();
  VERIFY( other );
  f = std::move(f).resume();
  VERIFY( f.can_resume() );
  std::thread([&] { other = f.can_resume(); }).join();
  VERIFY( !other );
  f = std::move(f).resume();
  VERIFY( f.empty() );
}

// A fiber that has not been started has no owner, also if it was prepared by
// another thread.  Its functions use the thread-local variables of the thread
// that resumes it.
void
test_owner()
{
  int* in_function = nullptr;
  int* in_entry = nullptr;
  fiber_context f([&](fiber_context&& c) {
    ++counter;
    in_entry = &counter;
    c = std::move(c).resume();
    ++counter;
    return std::move(c);
  });
  // ThreadSanitizer does not see all that std::latch does.
  std::atomic<bool> suspended(false), checked(false);
  auto wait = [](const std::atomic<bool>& b) {
    while (!b.load())
      std::this_thread::yield();
  };
  bool owner = false;
  int value = 0;
  std::thread t([&] {
    f = std::move(f).resume_with([&](fiber_context&& c) {
      ++counter;
      in_function = &counter;
      return std::move(c);
    });
    owner = f.can_resume() && in_entry == &counter && in_function == &counter;
    suspended = true;
    wait(checked);
    f = std::move(f).resume();
    value = counter;
  });
  wait(suspended);
  bool not_owner = !f.can_resume();
  checked = true;
  t.join();
  VERIFY( owner );
  VERIFY( not_owner );
  VERIFY( value == 3 );
  VERIFY( counter == 0 );
  VERIFY( f.empty() );
}

// Another thread ends the fiber.
void
test_unwind()
{
  struct Set
  {
    bool& b;
    ~Set() { b = true; }
  };
  bool destroyed = false;
  fiber_context f([&](fiber_context&& c) {
    Set s{destroyed};
    c = std::move(c).resume();
    return std::move(c);
  });
  bool started = false;
  fiber_context g([&](fiber_context&& c) {
    started = true;
    return std::move(c);
  });
  std::thread([&] {
    f = std::move(f).resume();
    unwind(std::move(f));
    unwind(std::move(g));
  }).join();
  VERIFY( f.empty() );
  VERIFY( g.empty() );
  VERIFY( destroyed );
  VERIFY( !started );
}

int
main()
{
  test_can_resume();
  test_owner();
  test_unwind();
}
