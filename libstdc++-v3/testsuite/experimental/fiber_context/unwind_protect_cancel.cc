// { dg-do run { target { c++20 && { *-*-linux-gnu* } } } }
// { dg-require-effective-target fiber_switch }
// { dg-options "-lstdc++exp" }
// { dg-additional-options "-ffiber-protect-unwind" }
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

// A thread ends while it unwinds a fiber.  This is a forced unwind, too, which
// -ffiber-protect-unwind must not stop.

#include <experimental/fiber_context>
#include <string>
#include <pthread.h>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

std::string s;

struct Log
{
  char c;
  ~Log() { (s += '~') += c; }
};

void*
end_thread(void* again)
{
  fiber_context f([=](fiber_context&& c) {
    Log l{'f'};
    try { c = std::move(c).resume(); }
    catch (...)
      {
	s += "caught";
	if (again)
	  try { throw; }
	  catch (...) { pthread_exit(nullptr); }
	pthread_exit(nullptr);
      }
    s += "behind";
    return std::move(c);
  });
  f = std::move(f).resume();
  unwind(std::move(f));
  s += "behind";
  return nullptr;
}

int
main()
{
  int arg;
  for (void* again : { static_cast<void*>(nullptr), static_cast<void*>(&arg) })
    {
      s.clear();
      pthread_t t;
      VERIFY( pthread_create(&t, nullptr, end_thread, again) == 0 );
      VERIFY( pthread_join(t, nullptr) == 0 );
      VERIFY( s == "caught~f" );
    }
}
