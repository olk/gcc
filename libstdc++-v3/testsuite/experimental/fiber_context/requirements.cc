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

// The members of fiber_context, P0876 [fiber.context.class].

#include <experimental/fiber_context>
#include <functional>

#ifndef __cpp_lib_experimental_fiber_context
# error "Feature-test macro for fiber_context missing"
#elif __cpp_lib_experimental_fiber_context < 202607L
# error "Feature-test macro for fiber_context has wrong value"
#endif

using std::experimental::fiber_context;

using entry = fiber_context (*)(fiber_context&&);
using deleter = void (*)(std::span<std::byte>);

static_assert( std::is_nothrow_default_constructible_v<fiber_context> );
static_assert( ! std::is_copy_constructible_v<fiber_context> );
static_assert( ! std::is_copy_assignable_v<fiber_context> );
static_assert( ! std::is_constructible_v<fiber_context, fiber_context&> );
static_assert( std::is_nothrow_move_constructible_v<fiber_context> );
static_assert( std::is_nothrow_move_assignable_v<fiber_context> );
static_assert( std::is_nothrow_swappable_v<fiber_context> );
static_assert( sizeof(fiber_context) == sizeof(void*) );

static_assert( std::is_constructible_v<fiber_context, entry> );
static_assert( ! std::is_convertible_v<entry, fiber_context> );
static_assert( std::is_constructible_v<fiber_context, entry,
				       std::span<std::byte>, deleter> );

static_assert( ! std::is_convertible_v<fiber_context, bool> );
static_assert( std::is_constructible_v<bool, fiber_context> );

template<typename T>
  concept can_resume_lvalue = requires (T& t) { t.resume(); };

template<typename T>
  concept can_resume_with_lvalue
    = requires (T& t) { t.resume_with(std::identity()); };

static_assert( ! can_resume_lvalue<fiber_context> );
static_assert( ! can_resume_with_lvalue<fiber_context> );
static_assert( std::is_same_v<decltype(fiber_context().resume()),
			      fiber_context> );
static_assert( std::is_same_v<
		 decltype(fiber_context().resume_with(std::identity())),
		 fiber_context> );

template<typename T>
  concept equality_comparable = requires (const T& t) { t == t; };

static_assert( ! equality_comparable<fiber_context> );

static_assert( noexcept(std::declval<const fiber_context&>().can_resume()) );
static_assert( noexcept(std::declval<const fiber_context&>().empty()) );
static_assert( noexcept(bool(std::declval<const fiber_context&>())) );
static_assert( noexcept(std::declval<fiber_context&>()
			  .swap(std::declval<fiber_context&>())) );

// An extension.
template<typename T>
  concept can_unwind
    = requires (T&& t) { std::experimental::unwind(std::forward<T>(t)); };

static_assert( can_unwind<fiber_context> );
static_assert( ! can_unwind<fiber_context&> );
static_assert( std::is_void_v<
		 decltype(std::experimental::unwind(fiber_context()))> );
