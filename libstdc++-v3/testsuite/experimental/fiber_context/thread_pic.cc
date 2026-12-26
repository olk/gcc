// { dg-do run { target c++20 } }
// { dg-require-effective-target fiber_switch }
// { dg-options "-lstdc++exp" }
// { dg-additional-options "-pthread" { target pthread } }
// { dg-additional-options "-O2 -fPIC" { target fpic } }
// { dg-skip-if "gold rejects TLS relocations in the large code model" { *-*-* } { { "-mcmodel=large" "-fuse-ld=gold" } } { "" } }
// { dg-skip-if "GCC cannot call __tls_get_addr indirectly" { i?86-*-* x86_64-*-* } { "-mforce-indirect-call" } { "" } }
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

// The address of a thread-local variable comes from a call in
// position-independent code.  The compiler must not move the call in front of
// the switch that starts the fiber.

#include "thread.cc"
