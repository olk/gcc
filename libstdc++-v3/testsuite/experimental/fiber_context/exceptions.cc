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

// Each fiber has its own exceptions.

#include <experimental/fiber_context>
#include <exception>
#include <stdexcept>
#include <string>
#include <vector>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

struct Error : std::runtime_error
{ using runtime_error::runtime_error; };

// An exception of the function passed to resume_with leaves the call that the
// fiber was suspended in.
void
test_throw_from_function()
{
  std::string s;
  fiber_context main;
  fiber_context f([&](fiber_context&& c) {
    try
      {
	c = std::move(c).resume();
      }
    catch (const Error& e)
      {
	s = e.what();
	return std::move(main);
      }
    return std::move(c);
  });
  f = std::move(f).resume();
  f = std::move(f).resume_with([&](fiber_context&& c) -> fiber_context {
    main = std::move(c);
    throw Error("abc");
  });
  VERIFY( f.empty() );
  VERIFY( main.empty() );
  VERIFY( s == "abc" );
  VERIFY( std::uncaught_exceptions() == 0 );
}

struct Log
{
  std::string& s;
  char c;

  ~Log()
  { ((s += c) += char('0' + std::uncaught_exceptions())) += ' '; }
};

[[gnu::noinline]]
void
frames(int n, fiber_context& c, std::string& s)
{
  Log log{s, char('a' + n)};
  if (n == 0)
    c = std::move(c).resume();
  else if (n == 1)
    try { frames(n - 1, c, s); }
    catch (...) { s += "rethrow "; throw; }
  else
    frames(n - 1, c, s);
}

// End a fiber with an exception.
void
test_unwind_with_exception()
{
  struct Stop { };
  std::string s;
  fiber_context main;
  fiber_context f([&](fiber_context&& c) {
    try { frames(2, c, s); }
    catch (Stop) { return std::move(main); }
    return std::move(c);
  });
  f = std::move(f).resume();
  VERIFY( s.empty() );
  f = std::move(f).resume_with([&](fiber_context&& c) -> fiber_context {
    main = std::move(c);
    throw Stop();
  });
  VERIFY( f.empty() );
  VERIFY( s == "a1 rethrow b1 c1 " );
}

std::string
current()
{
  try { throw; }
  catch (const std::exception& e) { return e.what(); }
}

// The exception that is handled belongs to the fiber, also for the function
// that is called on top of it.
void
test_handled()
{
  std::string s;
  fiber_context f([&](fiber_context&& c) {
    try { throw Error("fiber"); }
    catch (const Error&)
      {
	c = std::move(c).resume();
	s += current() + ' ';
      }
    VERIFY( !std::current_exception() );
    return std::move(c);
  });
  try { throw Error("main"); }
  catch (const Error&)
    {
      f = std::move(f).resume();
      s += current() + ' ';
      f = std::move(f).resume_with([&](fiber_context&& c) {
	s += current() + ' ';
	return std::move(c);
      });
      s += current() + ' ';
    }
  VERIFY( f.empty() );
  VERIFY( s == "main fiber fiber main " );
  VERIFY( !std::current_exception() );
}

// A handler ends in the fiber that entered it, in any order.
void
test_lifetime()
{
  struct Tracked
  {
    std::string* s;
    char c;
    Tracked(std::string* s, char c) : s(s), c(c) { }
    Tracked(const Tracked&) = default;
    ~Tracked() { (*s += '~') += c; }
  };
  std::string s;
  fiber_context f([&](fiber_context&& c) {
    try { throw Tracked(&s, 'f'); }
    catch (const Tracked&)
      {
	c = std::move(c).resume();
	s += 'f';
      }
    return std::move(c);
  });
  try { throw Tracked(&s, 'm'); }
  catch (const Tracked&)
    {
      f = std::move(f).resume();
      s += 'm';
    }
  f = std::move(f).resume();
  VERIFY( f.empty() );
  VERIFY( s == "m~mf~f" );
}

// Two fibers switch in destructors that run because of an exception and in
// handlers, P0876 appendix C.
fiber_context other;
std::vector<std::string> reports;

void
hop(std::string where)
{
  auto report = [&](const char* when) {
    std::string r = where + ' ' + when + ' '
		      + char('0' + std::uncaught_exceptions()) + ' ';
    reports.push_back(r + (std::current_exception() ? current() : "none"));
  };
  report("before");
  std::move(other).resume_with([](fiber_context&& previous) {
    other = std::move(previous);
    return fiber_context();
  });
  report("after");
}

struct Hop
{
  std::string name;
  ~Hop() { hop(name + " destructor"); }
};

void
throw_and_hop(std::string name)
{
  try
    {
      Hop h{name};
      throw Error(name);
    }
  catch (const Error&)
    {
      hop(name + " handler");
    }
}

void
test_uncaught()
{
  other = fiber_context([](fiber_context&&) {
    throw_and_hop("fiber");
    return std::move(other);
  });
  hop("main");
  throw_and_hop("main");
  VERIFY( other.empty() );
  const std::vector<std::string> expected{
    "main before 0 none",
    "fiber destructor before 1 none",
    "main after 0 none",
    "main destructor before 1 none",
    "fiber destructor after 1 none",
    "fiber handler before 0 fiber",
    "main destructor after 1 none",
    "main handler before 0 main",
    "fiber handler after 0 fiber",
    "main handler after 0 main"
  };
  VERIFY( reports == expected );
}

int
main()
{
  test_throw_from_function();
  test_unwind_with_exception();
  test_handled();
  test_lifetime();
  test_uncaught();
}
