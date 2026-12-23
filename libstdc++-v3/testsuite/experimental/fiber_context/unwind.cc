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

// The extension unwind ends a fiber that is suspended.

#include <experimental/fiber_context>
#include <coroutine>
#include <cxxabi.h>
#include <exception>
#include <stdexcept>
#include <string>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

struct Error : std::runtime_error
{ using runtime_error::runtime_error; };

struct Log
{
  std::string& s;
  char c;
  ~Log() { (s += '~') += c; }
};

// An exception that tells when it is destroyed.
struct Tracked
{
  std::string* s;
  char c;
  Tracked(std::string* s, char c) : s(s), c(c) { }
  Tracked(const Tracked&) = default;
  ~Tracked() { (*s += '~') += c; }
};

[[gnu::noinline]]
void
suspend(fiber_context& c, std::string& s)
{
  Log l{s, 's'};
  c = std::move(c).resume();
  s += "resumed";
}

std::byte memory[64 * 1024];

// The objects are destroyed from the innermost function outwards, then the
// function of the fiber.  There is no exception.
void
test_suspended()
{
  struct First
  {
    std::string& s;
    ~First()
    {
      VERIFY( std::uncaught_exceptions() == 0 );
      VERIFY( !std::current_exception() );
      s += "first";
    }
  };
  struct Entry
  {
    std::string* s;
    explicit Entry(std::string& s) : s(&s) { }
    Entry(Entry&& e) : s(e.s) { e.s = nullptr; }
    ~Entry() { if (s) *s += "~entry"; }

    [[gnu::noinline]]
    void
    inner(fiber_context& c)
    {
      First f{*s};
      c = std::move(c).resume();
      *s += "resumed";
    }

    fiber_context
    operator()(fiber_context&& c)
    {
      Log a{*s, 'a'};
      try
	{
	  Log b{*s, 'b'};
	  try { inner(c); }
	  catch (...)
	    {
	      VERIFY( !std::current_exception() );
	      *s += "rethrow";
	      throw;
	    }
	}
      catch (const std::exception&) { *s += "exception"; }
      *s += "resumed";
      return std::move(c);
    }
  };
  std::string s;
  fiber_context f(Entry(s), memory,
		  [&](std::span<std::byte>) { s += "deleter"; });
  f = std::move(f).resume();
  VERIFY( s.empty() );
  unwind(std::move(f));
  VERIFY( f.empty() );
  VERIFY( s == "firstrethrow~b~a~entrydeleter" );
  VERIFY( std::uncaught_exceptions() == 0 );
  VERIFY( !std::current_exception() );

  // On a stack that the library allocates.
  s.clear();
  f = fiber_context(Entry(s));
  f = std::move(f).resume();
  unwind(std::move(f));
  VERIFY( f.empty() );
  VERIFY( s == "firstrethrow~b~a~entry" );

  // The fiber has not been started.
  s.clear();
  f = fiber_context(Entry(s), memory,
		    [&](std::span<std::byte>) { s += "deleter"; });
  unwind(std::move(f));
  VERIFY( f.empty() );
  VERIFY( s == "~entrydeleter" );
}

enum Body { nothing, returns, rethrows, resumes };

template<typename T, Body B>
  [[gnu::noinline]]
  void
  handler(fiber_context& c, fiber_context& other, std::string& s)
  {
    Log l{s, 'h'};
    auto body = [&] {
      s += "caught";
      if constexpr (B == resumes)
	{
	  other = std::move(other).resume();
	  s += "back";
	}
    };
    if constexpr (std::is_void_v<T>)
      try { suspend(c, s); }
      catch (...)
	{
	  body();
	  if constexpr (B == returns)
	    return;
	  else if constexpr (B == rethrows)
	    throw;
	}
    else
      try { suspend(c, s); }
      catch (const T&)
	{
	  body();
	  if constexpr (B == rethrows)
	    throw;
	}
    s += "behind";
  }

template<typename T, Body B>
  std::string
  unwind_handler()
  {
    std::string s;
    fiber_context other([&](fiber_context&& c) {
      s += "other";
      return std::move(c);
    });
    fiber_context f([&](fiber_context&& c) {
      Log l{s, 'e'};
      handler<T, B>(c, other, s);
      s += "behind";
      return std::move(c);
    });
    f = std::move(f).resume();
    unwind(std::move(f));
    VERIFY( f.empty() );
    if (other)
      unwind(std::move(other));
    VERIFY( std::uncaught_exceptions() == 0 );
    VERIFY( !std::current_exception() );
    return s;
  }

// Handlers for a type are not entered.  A handler for everything is, but the
// fiber does not continue behind it.
void
test_handlers()
{
  VERIFY( (unwind_handler<int, nothing>()) == "~s~h~e" );
  VERIFY( (unwind_handler<Error, nothing>()) == "~s~h~e" );
  VERIFY( (unwind_handler<void, nothing>()) == "~scaught~h~e" );
  VERIFY( (unwind_handler<void, returns>()) == "~scaught~h~e" );
  VERIFY( (unwind_handler<void, rethrows>()) == "~scaught~h~e" );
  VERIFY( (unwind_handler<void, resumes>()) == "~scaughtotherback~h~e" );
  // This type matches the unwinding.  The handler has to rethrow it.
  VERIFY( (unwind_handler<abi::__forced_unwind, rethrows>())
	    == "~scaught~h~e" );
}

// Several handlers in a row end without rethrowing.
void
test_nested_handlers()
{
  std::string s;
  fiber_context f([&](fiber_context&& c) {
    for (int i = 0; i < 2; ++i)
      try
	{
	  Log a{s, 'a'};
	  try
	    {
	      Log b{s, 'b'};
	      suspend(c, s);
	    }
	  catch (...) { s += '1'; }
	  s += "behind";
	}
      catch (...) { s += '2'; continue; }
    s += "behind";
    return std::move(c);
  });
  f = std::move(f).resume();
  unwind(std::move(f));
  VERIFY( f.empty() );
  VERIFY( s == "~s~b1~a2" );
  VERIFY( std::uncaught_exceptions() == 0 );
}

// The fiber is suspended in a handler: the exception is destroyed.  The fiber
// that calls unwind keeps its own exception.
void
test_in_handler()
{
  std::string s;
  fiber_context f([&](fiber_context&& c) {
    // The exception is gone when this handler is entered.
    try
      {
	try { throw Tracked(&s, 'f'); }
	catch (const Tracked&) { suspend(c, s); }
      }
    catch (...) { s += "caught"; }
    s += "behind";
    return std::move(c);
  });
  f = std::move(f).resume();
  try { throw Tracked(&s, 'm'); }
  catch (const Tracked& t)
    {
      unwind(std::move(f));
      VERIFY( f.empty() );
      VERIFY( std::current_exception() );
      s += t.c;
    }
  VERIFY( s == "~s~fcaughtm~m" );
  VERIFY( std::uncaught_exceptions() == 0 );
  VERIFY( !std::current_exception() );
}

// A handler that caught the unwinding resumes a fiber that is suspended in a
// handler, too.
void
test_two_handlers()
{
  std::string s;
  fiber_context other([&](fiber_context&& c) {
    try { throw Error("other"); }
    catch (const Error& e)
      {
	c = std::move(c).resume();
	s += e.what();
      }
    return std::move(c);
  });
  fiber_context f([&](fiber_context&& c) {
    Log l{s, 'e'};
    try { suspend(c, s); }
    catch (...)
      {
	VERIFY( c.empty() );
	other = std::move(other).resume();
	VERIFY( !other.empty() );
	throw;
      }
    s += "behind";
    return std::move(c);
  });
  f = std::move(f).resume();
  unwind(std::move(f));
  VERIFY( f.empty() );
  VERIFY( s == "~s~e" );
  other = std::move(other).resume();
  VERIFY( other.empty() );
  VERIFY( s == "~s~eother" );
  VERIFY( std::uncaught_exceptions() == 0 );
}

// Unwind a fiber that is suspended in the function f, also if f is called in a
// handler for another exception.
template<typename F>
  void
  test_function(F f, const std::string& expected)
  {
    for (bool in_handler : { false, true })
      {
	std::string s;
	fiber_context g([&](fiber_context&& c) {
	  Log l{s, 'e'};
	  if (in_handler)
	    try { throw Tracked(&s, 'h'); }
	    catch (const Tracked&) { f(c, s); }
	  else
	    f(c, s);
	  s += "behind";
	  return std::move(c);
	});
	g = std::move(g).resume();
	unwind(std::move(g));
	VERIFY( g.empty() );
	VERIFY( s == expected + (in_handler ? "~h~e" : "~e") );
	VERIFY( std::uncaught_exceptions() == 0 );
	VERIFY( !std::current_exception() );
      }
  }

// Both handlers can end with the same code, because there is no other cleanup.
// An exception cannot leave the first one, but the unwinding goes on from the
// end of the second one.
[[gnu::noinline]]
void
two_types(fiber_context& c, std::string& s)
{
  try { suspend(c, s); }
  catch (const std::exception&) { s += "exception"; }
  catch (...) { s += "caught"; }
  s += "behind";
}

// Find out what the current exception is.
[[gnu::noinline]]
void
classify(std::string& s)
{
  try { throw; }
  catch (const std::exception&) { s += "exception"; }
  catch (...) { s += "unknown"; }
  s += "classified";
}

void
test_caught_again()
{
  test_function(two_types, "~scaught");

  // A handler rethrows the unwinding and catches it again.
  test_function([](fiber_context& c, std::string& s) {
    try { suspend(c, s); }
    catch (...)
      {
	classify(s);
	s += "caught";
      }
    s += "behind";
  }, "~sunknownclassifiedcaught");

  // An exception leaves the inner handler, but not the outer one.
  test_function([](fiber_context& c, std::string& s) {
    try { suspend(c, s); }
    catch (...)
      {
	try
	  {
	    try { throw; }
	    catch (...) { throw Tracked(&s, 'x'); }
	  }
	catch (const Tracked&) { s += "inner"; }
	s += "caught";
      }
    s += "behind";
  }, "~sinner~xcaught");

  // Handlers that rethrow it do not count it as an exception.
  test_function([](fiber_context& c, std::string& s) {
    struct Count
    { ~Count() { VERIFY( std::uncaught_exceptions() == 0 ); } } count;
    try { suspend(c, s); }
    catch (...) { throw; }
  }, "~s");
}

// Nothing catches an exception that a handler throws after it has caught the
// unwinding.  The exception is destroyed.
void
test_not_caught()
{
  test_function([](fiber_context& c, std::string& s) {
    try { suspend(c, s); }
    catch (...)
      {
	Log l{s, 'l'};
	throw Tracked(&s, 'x');
      }
  }, "~s~x~l");

  test_function([](fiber_context& c, std::string& s) {
    try { suspend(c, s); }
    catch (...)
      {
	try { throw; }
	catch (...) { throw Tracked(&s, 'x'); }
      }
  }, "~s~x");

  test_function([](fiber_context& c, std::string& s) {
    try { suspend(c, s); }
    catch (...)
      {
	try { throw Tracked(&s, 'x'); }
	catch (const Tracked&) { s += "inner"; throw; }
      }
  }, "~sinner~x");

  // The object p refers to the exception until it is destroyed.
  test_function([](fiber_context& c, std::string& s) {
    std::exception_ptr p;
    try { throw Tracked(&s, 'x'); }
    catch (...) { p = std::current_exception(); }
    Log l{s, 'l'};
    try { suspend(c, s); }
    catch (...) { std::rethrow_exception(p); }
  }, "~s~l~x");
}

#ifdef PROTECT_UNWIND
// The compiler puts a handler for everything around the body of a coroutine.
struct Task
{
  struct promise_type
  {
    std::string& s;
    promise_type(fiber_context&, std::string& s) : s(s) { }
    Task get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() { }
    void unhandled_exception() { s += "unhandled"; throw Tracked(&s, 'x'); }
  };
};

Task
coroutine(fiber_context& c, std::string& s)
{
  Log l{s, 'l'};
  suspend(c, s);
  co_return;
}

// Another handler would catch the exception that is thrown.  Without
// -ffiber-protect-unwind this terminates the program, see terminate.cc.
void
test_protected()
{
  test_function([](fiber_context& c, std::string& s) {
    try
      {
	Log m{s, 'm'};
	try { suspend(c, s); }
	catch (...)
	  {
	    Log l{s, 'l'};
	    throw Tracked(&s, 'x');
	  }
      }
    catch (const Tracked&) { s += "caught"; }
    s += "behind";
  }, "~s~l~x~m");

  // The second handler catches the unwinding, not the exception.
  test_function([](fiber_context& c, std::string& s) {
    try
      {
	try { suspend(c, s); }
	catch (...) { throw Tracked(&s, 'x'); }
      }
    catch (...)
      {
	VERIFY( !std::current_exception() );
	s += "caught";
	throw Tracked(&s, 'y');
      }
  }, "~s~xcaught~y");

  test_function([](fiber_context& c, std::string& s) {
    try
      {
	try { suspend(c, s); }
	catch (...)
	  {
	    try { throw Tracked(&s, 'x'); }
	    catch (const Tracked&) { s += "inner"; throw; }
	  }
      }
    catch (const Tracked&) { s += "caught"; }
    s += "behind";
  }, "~sinner~x");

  test_function([](fiber_context& c, std::string& s) {
    std::exception_ptr p;
    try { throw Tracked(&s, 'x'); }
    catch (...) { p = std::current_exception(); }
    Log l{s, 'l'};
    try
      {
	try { suspend(c, s); }
	catch (...) { std::rethrow_exception(p); }
      }
    catch (const Tracked&) { s += "caught"; }
    s += "behind";
  }, "~s~l~x");

  // The exception is destroyed when it leaves the outer one of the handlers
  // that have caught the unwinding.
  test_function([](fiber_context& c, std::string& s) {
    try
      {
	try { suspend(c, s); }
	catch (...)
	  {
	    Log o{s, 'o'};
	    try { throw; }
	    catch (...)
	      {
		Log i{s, 'i'};
		throw Tracked(&s, 'x');
	      }
	  }
      }
    catch (const Tracked&) { s += "caught"; }
    s += "behind";
  }, "~s~i~o~x");

  test_function([](fiber_context& c, std::string& s) {
    try { coroutine(c, s); }
    catch (const Tracked&) { s += "caught"; }
    s += "behind";
  }, "~s~lunhandled~x");
}
#endif

// A destructor on the stack that is unwound ends another fiber.
void
test_owner()
{
  struct Owner
  {
    fiber_context f;
    std::string& s;
    ~Owner()
    {
      s += "[";
      unwind(std::move(f));
      s += "]";
    }
  };
  std::string s;
  fiber_context f([&](fiber_context&& c) {
    fiber_context g([&](fiber_context&& d) {
      suspend(d, s);
      return std::move(d);
    });
    g = std::move(g).resume();
    Owner owner{std::move(g), s};
    Log l{s, 'l'};
    c = std::move(c).resume();
    return std::move(c);
  });
  f = std::move(f).resume();
  unwind(std::move(f));
  VERIFY( f.empty() );
  VERIFY( s == "~l[~s]" );
  VERIFY( std::uncaught_exceptions() == 0 );
}

struct Set
{
  bool& b;
  ~Set() { b = true; }
};

struct Generator
{
  fiber_context f;

  [[gnu::noinline]]
  void
  release_and_throw()
  {
    fiber_context g(std::move(f));
    throw 1;
  }
};

[[gnu::noinline]]
void
leave_by_exception(fiber_context&& f, bool& b)
{
  Generator g{std::move(f)};
  Set s{b};
  g.release_and_throw();
}

[[gnu::noinline]]
void
leave_by_unwind(fiber_context&& f, fiber_context& c, bool& b)
{
  Generator g{std::move(f)};
  Set s{b};
  c = std::move(c).resume();
}

// What a destructor writes is not lost if ~fiber_context, which terminates the
// program under a condition, is the next destructor, PR tree-optimization/128755.
void
test_store()
{
  bool set = false;
  try { leave_by_exception(fiber_context(), set); }
  catch (int) { VERIFY( set ); }
  VERIFY( set );

  bool in_function = false, in_entry = false;
  fiber_context f([&](fiber_context&& c) {
    Set s{in_entry};
    leave_by_unwind(fiber_context(), c, in_function);
    return std::move(c);
  });
  f = std::move(f).resume();
  unwind(std::move(f));
  VERIFY( in_function );
  VERIFY( in_entry );
}

[[gnu::noinline]]
int
deep(int n, fiber_context& c, int& count, int& handlers)
{
  struct Count
  {
    int& count;
    int n;
    ~Count()
    {
      VERIFY( count == n );
      ++count;
    }
  } count_frame{count, n};

  char buffer[1024];
  asm ("" : : "r" (buffer) : "memory");
  if (n == 0)
    c = std::move(c).resume();
  else if (n % 8 == 0)
    try { return deep(n - 1, c, count, handlers) + buffer[0]; }
    catch (...)
      {
	++handlers;
	if (n % 16)
	  throw;
      }
  else
    return deep(n - 1, c, count, handlers) + buffer[0];
  return -1;
}

void
test_deep()
{
  for (int i = 0; i < 64; ++i)
    {
      int count = 0, handlers = 0;
      fiber_context f([&](fiber_context&& c) {
	deep(32, c, count, handlers);
	return std::move(c);
      });
      f = std::move(f).resume();
      VERIFY( count == 0 );
      unwind(std::move(f));
      VERIFY( f.empty() );
      VERIFY( count == 33 );
      VERIFY( handlers == 4 );
    }
}

int
main()
{
  test_suspended();
  test_handlers();
  test_nested_handlers();
  test_in_handler();
  test_two_handlers();
  test_caught_again();
  test_not_caught();
#ifdef PROTECT_UNWIND
  test_protected();
#endif
  test_owner();
  test_store();
  test_deep();
}
