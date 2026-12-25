// { dg-do run { target { c++20 && split_stack } } }
// { dg-require-effective-target fiber_switch }
// { dg-require-effective-target gold }
// { dg-require-effective-target fpic }
// { dg-skip-if "gold does not support the large code model" { *-*-* } { "-mcmodel=large" } { "" } }
// { dg-options "-fPIC -fsplit-stack -fuse-ld=gold -ffiber-stack-size=16KiB -lstdc++exp" }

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

// Code for shared libraries uses other functions of libgcc for the switch.

#include "split_stack.cc"
