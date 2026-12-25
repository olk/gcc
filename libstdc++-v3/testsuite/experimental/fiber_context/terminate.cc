// { dg-do run { target c++20 } }
// { dg-require-effective-target fiber_switch }
// { dg-options "-lstdc++exp" }
// { dg-skip-if "tests the default unwind behavior" { *-*-* } { "-ffiber-protect-unwind" } { "" } }
// { dg-require-fork "" }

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

// Where the program has to be terminated.

#include <experimental/fiber_context>
#include <cstdio>
#include <cstdlib>
#include <cxxabi.h>
#include <exception>
#include <stdexcept>
#include <unwind.h>
#include <sys/wait.h>
#include <unistd.h>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

// The status of a program that std::terminate has ended.
constexpr int terminated = 42;

// What the terminate handler has to find.
bool expect_exception = false;

void
terminate_handler()
{
  if (bool(std::current_exception()) != expect_exception)
    _exit(1);
  // Unwinding has no type.
  if (bool(abi::__cxa_current_exception_type()) != expect_exception)
    _exit(2);
  _exit(terminated);
}

// Run a function in a process of its own.
void
test(const char* name, void (*f)())
{
  pid_t pid = fork();
  VERIFY( pid != -1 );
  if (pid == 0)
    {
      std::set_terminate(terminate_handler);
      f();
      _exit(3);
    }
  int status = 0;
  VERIFY( waitpid(pid, &status, 0) == pid );
  if (!WIFEXITED(status) || WEXITSTATUS(status) != terminated)
    std::fprintf(stderr, "%s: status %#x\n", name, unsigned(status));
  VERIFY( WIFEXITED(status) && WEXITSTATUS(status) == terminated );
}

fiber_context
back(fiber_context&& f)
{ return std::move(f); }

void
destroy()
{ fiber_context f(back); }

void
destroy_suspended()
{
  fiber_context f([](fiber_context&& c) {
    c = std::move(c).resume();
    return std::move(c);
  });
  f = std::move(f).resume();
}

void
assign()
{
  fiber_context f(back), g(back);
  f = std::move(g);
}

void
assign_self()
{
  fiber_context f(back);
  fiber_context& r = f;
  f = std::move(r);
}

fiber_context keep;

void
return_empty()
{
  fiber_context f([](fiber_context&& c) {
    keep = std::move(c);
    return fiber_context();
  });
  f = std::move(f).resume();
}

void
throw_from_entry()
{
  expect_exception = true;
  fiber_context f([](fiber_context&& c) -> fiber_context {
    keep = std::move(c);
    throw std::runtime_error("");
  });
  f = std::move(f).resume();
}

[[gnu::noinline]]
void
suspend(fiber_context& c)
{ c = std::move(c).resume(); }

// Unwind a fiber that runs a function which must not be left.
template<typename F>
  void
  unwind_fiber(F f)
  {
    fiber_context g([=](fiber_context&& c) -> fiber_context {
      f(c);
      _exit(4);
    });
    g = std::move(g).resume();
    unwind(std::move(g));
    _exit(5);
  }

void
unwind_noexcept()
{ unwind_fiber([](fiber_context& c) noexcept { suspend(c); }); }

// The handler ends in a function that is noexcept.
void
unwind_noexcept_handler()
{
  unwind_fiber([](fiber_context& c) noexcept {
    try { suspend(c); }
    catch (...) { }
  });
}

// Another exception replaces the unwinding.  The program is terminated when the
// handler is left, so there is no current exception.
void
unwind_throw()
{
  unwind_fiber([](fiber_context& c) {
    try
      {
	try { suspend(c); }
	catch (...) { throw std::runtime_error(""); }
      }
    catch (const std::runtime_error&) { _exit(6); }
  });
}

struct Throws
{
  ~Throws() noexcept(false) { throw 1; }
};

// Nothing catches the other exception, and its destructor throws.
void
unwind_throw_destructor()
{
  expect_exception = true;
  unwind_fiber([](fiber_context& c) {
    try { suspend(c); }
    catch (...) { throw Throws(); }
  });
}

// The first fiber of a thread.
void
unwind_main()
{
  fiber_context f([](fiber_context&& c) -> fiber_context {
    unwind(std::move(c));
    _exit(6);
  });
  f = std::move(f).resume();
}

// The fiber waits in a handler that has caught the unwinding.
void
unwind_again()
{
  static fiber_context other([](fiber_context&& c) -> fiber_context {
    unwind(std::move(c));
    _exit(6);
  });
  unwind_fiber([](fiber_context& c) {
    try { suspend(c); }
    catch (...) { other = std::move(other).resume(); }
  });
}

// There is an object for a fiber on the stack that is unwound.
void
unwind_not_empty()
{
  unwind_fiber([](fiber_context& c) {
    try { suspend(c); }
    catch (...)
      {
	fiber_context other([](fiber_context&& d) {
	  return std::move(d).resume();
	});
	other = std::move(other).resume();
	if (other.empty())
	  _exit(6);
      }
  });
}

int
main()
{
  test("destroy", destroy);
  test("destroy_suspended", destroy_suspended);
  test("assign", assign);
  test("assign_self", assign_self);
  test("return_empty", return_empty);
  test("throw_from_entry", throw_from_entry);
  test("unwind_noexcept", unwind_noexcept);
  test("unwind_noexcept_handler", unwind_noexcept_handler);
  test("unwind_throw", unwind_throw);
  test("unwind_throw_destructor", unwind_throw_destructor);
  test("unwind_main", unwind_main);
  test("unwind_again", unwind_again);
  test("unwind_not_empty", unwind_not_empty);
}
