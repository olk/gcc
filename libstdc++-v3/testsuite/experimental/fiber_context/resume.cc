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

#include <experimental/fiber_context>
#include <functional>
#include <memory>
#include <string>
#include <testsuite_hooks.h>

using std::experimental::fiber_context;

fiber_context
back(fiber_context&& f)
{ return std::move(f); }

void
test_empty()
{
  fiber_context e;
  VERIFY( e.empty() );
  VERIFY( !e );
  VERIFY( !e.can_resume() );

  fiber_context f(back);
  VERIFY( !f.empty() );
  VERIFY( bool(f) );
  VERIFY( f.can_resume() );
  f = std::move(f).resume();
  VERIFY( f.empty() );
}

void
test_move()
{
  std::string s;
  fiber_context f([&](fiber_context&& c) { s += 'f'; return std::move(c); });
  fiber_context g(std::move(f));
  VERIFY( f.empty() );
  VERIFY( !g.empty() );
  fiber_context h;
  h = std::move(g);
  VERIFY( g.empty() );
  VERIFY( !h.empty() );

  fiber_context i([&](fiber_context&& c) { s += 'i'; return std::move(c); });
  h.swap(i);
  h = std::move(h).resume();
  VERIFY( s == "i" );
  swap(h, i);
  VERIFY( i.empty() );
  h = std::move(h).resume();
  VERIFY( s == "if" );
  VERIFY( h.empty() );
}

// The function runs when the fiber is resumed, not before, and finds that no
// object represents the running fiber.
void
test_entry()
{
  int i = 0;
  bool caller_empty = true;
  bool self_empty = false;
  fiber_context f;
  f = fiber_context([&](fiber_context&& c) {
    caller_empty = c.empty();
    self_empty = f.empty();
    i = 1;
    c = std::move(c).resume();
    i = 2;
    return std::move(c);
  });
  VERIFY( i == 0 );
  f = std::move(f).resume();
  VERIFY( i == 1 );
  VERIFY( !caller_empty );
  VERIFY( self_empty );
  VERIFY( !f.empty() );
  f = std::move(f).resume();
  VERIFY( i == 2 );
  VERIFY( f.empty() );
}

// Values that are live across a switch, in registers of all kinds.
void
test_generator()
{
  unsigned value = 0;
  fiber_context g([&](fiber_context&& c) {
    unsigned a = 0, b = 1;
    double x = 0.5;
    for (int i = 0; i < 20; ++i)
      {
	value = a + unsigned(x);
	c = std::move(c).resume();
	unsigned n = a + b;
	a = b;
	b = n;
	x *= 1.25;
      }
    return std::move(c);
  });
  unsigned a = 0, b = 1, n = 0;
  double x = 0.5;
  while ((g = std::move(g).resume()))
    {
      VERIFY( value == a + unsigned(x) );
      unsigned next = a + b;
      a = b;
      b = next;
      x *= 1.25;
      ++n;
    }
  VERIFY( n == 20 );
}

// A fiber ends by returning another fiber than the one that resumed it.  That
// one receives an empty object.
void
test_successor()
{
  std::string s;
  fiber_context m;
  bool empty = false;
  fiber_context f1([&](fiber_context&& f) {
    s += "f1 ";
    empty = f.empty();
    return std::move(m);
  });
  fiber_context f2([&](fiber_context&& f) {
    s += "f2 ";
    m = std::move(f);
    return std::move(f1);
  });
  fiber_context r = std::move(f2).resume();
  VERIFY( r.empty() );
  VERIFY( empty );
  VERIFY( s == "f2 f1 " );
}

void
test_resume_with()
{
  std::string s;
  fiber_context f([&](fiber_context&& m) {
    s += "1 ";
    m = std::move(m).resume();
    s += "2 ";
    return std::move(m);
  });
  // The fiber has not been started: its function receives the result.
  f = std::move(f).resume_with([&](fiber_context&& m) {
    s += "a ";
    return std::move(m);
  });
  VERIFY( s == "a 1 " );
  f = std::move(f).resume_with([&](fiber_context&& m) {
    s += "b ";
    return std::move(m);
  });
  VERIFY( s == "a 1 b 2 " );
  VERIFY( f.empty() );

  // The function keeps the fiber, and the fiber receives nothing.
  bool empty = false;
  fiber_context m;
  fiber_context g([&](fiber_context&& c) {
    empty = c.empty();
    return std::move(m);
  });
  g = std::move(g).resume_with([&](fiber_context&& c) {
    m = std::move(c);
    return fiber_context();
  });
  VERIFY( empty );
  VERIFY( g.empty() );
}

struct NotMovable
{
  int calls = 0;

  NotMovable() = default;
  NotMovable(NotMovable&&) = delete;

  fiber_context
  operator()(fiber_context&& c) &
  {
    ++calls;
    return std::move(c);
  }

  fiber_context operator()(fiber_context&&) && = delete;
};

struct OnlyRvalue
{
  std::unique_ptr<int> p;
  int& result;

  fiber_context
  operator()(fiber_context&& c) &&
  {
    result = *p;
    return std::move(c);
  }
};

// Returns a reference.
struct Reference
{
  fiber_context&&
  operator()(fiber_context&& c)
  { return std::move(c); }
};

// The function is called as it was passed to resume_with, not copied.
void
test_resume_with_callables()
{
  fiber_context f([](fiber_context&& c) {
    for (int i = 0; i < 5; ++i)
      c = std::move(c).resume();
    return std::move(c);
  });
  f = std::move(f).resume();

  // is_invocable is checked for an rvalue, so wrap it.
  NotMovable nm;
  f = std::move(f).resume_with([&](fiber_context&& c) {
    return nm(std::move(c));
  });
  VERIFY( nm.calls == 1 );

  int result = 0;
  f = std::move(f).resume_with(OnlyRvalue{std::make_unique<int>(7), result});
  VERIFY( result == 7 );

  f = std::move(f).resume_with(back);
  f = std::move(f).resume_with(Reference());
  VERIFY( !f.empty() );
  f = std::move(f).resume_with(std::identity());
  VERIFY( f.empty() );
}

// A function that runs on top of one fiber resumes another one.
void
test_nested()
{
  std::string s;
  fiber_context b([&](fiber_context&& m) {
    s += "b1 ";
    m = std::move(m).resume();
    s += "b2 ";
    return std::move(m);
  });
  fiber_context c([&](fiber_context&& m) {
    s += "c1 ";
    m = std::move(m).resume();
    s += "c2 ";
    return std::move(m);
  });
  b = std::move(b).resume();
  c = std::move(c).resume();
  b = std::move(b).resume_with([&](fiber_context&& m) {
    s += "x ";
    c = std::move(c).resume_with([&](fiber_context&& n) {
      s += "y ";
      return std::move(n);
    });
    VERIFY( c.empty() );
    s += "z ";
    return std::move(m);
  });
  VERIFY( b.empty() );
  VERIFY( s == "b1 c1 x y c2 z b2 " );

  // The function returns a third fiber.
  s.clear();
  fiber_context main;
  fiber_context d([&](fiber_context&& m) {
    s += m.empty() ? "empty " : "fiber ";
    m = std::move(m).resume();
    VERIFY( m.empty() );
    s += "d ";
    return std::move(main);
  });
  fiber_context e([&](fiber_context&& m) {
    s += "e ";
    return std::move(m);
  });
  fiber_context r = std::move(d).resume_with([&](fiber_context&& m) {
    main = std::move(m);
    return std::move(e);
  });
  VERIFY( r.empty() );
  VERIFY( s == "fiber e d " );
}

int
main()
{
  test_empty();
  test_move();
  test_entry();
  test_generator();
  test_successor();
  test_resume_with();
  test_resume_with_callables();
  test_nested();
}
