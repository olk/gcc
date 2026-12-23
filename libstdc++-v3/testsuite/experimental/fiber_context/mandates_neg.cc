// { dg-do compile { target c++20 } }
// { dg-require-effective-target fiber_switch }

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

// The mandates of the constructors and of resume_with.

#include <experimental/fiber_context>

using std::experimental::fiber_context;

fiber_context entry(fiber_context&& f) { return std::move(f); }

void
test_entry()
{
  // Does not return a fiber_context.
  fiber_context f([](fiber_context&&) { }); // { dg-error "here" }
}

void
test_resume_with(fiber_context f)
{
  // Cannot be called with an rvalue.
  (void) std::move(f).resume_with([](fiber_context& g) { // { dg-error "here" }
    return std::move(g);
  });
}

void
test_deleter(std::span<std::byte> stack)
{
  // Cannot be called with a span.
  fiber_context f(entry, stack, [](int) { }); // { dg-error "here" }
}

// { dg-error "the function of a fiber must be callable" "" { target *-*-* } 0 }
// { dg-error "the argument of resume_with must be callable" "" { target *-*-* } 0 }
// { dg-error "the deleter must be callable with a span" "" { target *-*-* } 0 }
// { dg-prune-output "no match for call to" }
// { dg-prune-output "no matching function for call to" }
// { dg-prune-output "forming reference to void" }
// { dg-prune-output "no type named 'type' in" }
// { dg-prune-output "conversion from 'void' to non-scalar type" }
// { dg-prune-output "cannot bind non-const lvalue reference" }
