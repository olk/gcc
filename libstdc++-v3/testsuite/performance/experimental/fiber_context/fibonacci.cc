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

// Switch between fibers: a generator yields the values of a recursion.
//
// fib(n) = fib(n - 1) + fib(n - 2) has F(n + 1) leaves, fib(1) == 1 and
// fib(0) == 0.  The generator suspends its fiber at each leaf, and the caller
// adds up the values.  The program prints the time per value for n = 2 to 30,
// also relative to a plain recursion that passes each value to a callback.
//
// This is performance/fibonacci.cpp of Boost.Context, after the generator in
// "Stackful Coroutine Made Fast",
// https://photonlibos.github.io/blog/stackful-coroutine-made-fast

// Run the test single-threaded only: TEST_S

#include <experimental/fiber_context>
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <span>
#include <utility>

using std::experimental::fiber_context;

namespace
{
  // A digest of the values that depends on their order.
  struct Digest
  {
    std::uint64_t value = 0;
    std::uint64_t count = 0;

    void
    add(unsigned v) noexcept
    {
      value = value * 0x100000001b3 + v;
      ++count;
    }

    bool operator==(const Digest&) const = default;
  };

  // The number of leaves, F(n + 1).
  std::uint64_t
  leaves(int n) noexcept
  {
    std::uint64_t a = 1, b = 1;
    for (int i = 2; i <= n; ++i)
      a = std::exchange(b, a + b);
    return b;
  }

  using Callback = void (*)(Digest&, unsigned);

  void
  consume(Digest& d, unsigned v) noexcept
  { d.add(v); }

  // This is read at run time, so that the recursion does not inline the call.
  volatile Callback callback = consume;

  void
  fibonacci_recursion(int n, Callback f, Digest& d)
  {
    if (n < 2)
      {
	f(d, n);
	return;
      }
    fibonacci_recursion(n - 1, f, d);
    fibonacci_recursion(n - 2, f, d);
  }

  void
  solve_recursion(int n, Digest& d)
  { fibonacci_recursion(n, callback, d); }

  // All generators use the same stack.  Allocating one for each of them would
  // take most of the time for a small n.
  alignas(64) std::byte stack[64 * 1024];

  // The recursion on the stack of the fiber.
  void
  fibonacci_fiber(fiber_context& caller, int n, unsigned& value)
  {
    if (n < 2)
      {
	value = n;
	caller = std::move(caller).resume();
	return;
      }
    fibonacci_fiber(caller, n - 1, value);
    fibonacci_fiber(caller, n - 2, value);
  }

  void
  solve_generator(int n, Digest& d)
  {
    unsigned value = 0;
    fiber_context generator([n, &value](fiber_context&& caller) {
			      fibonacci_fiber(caller, n, value);
			      return std::move(caller);
			    },
			    stack, [](std::span<std::byte>) noexcept { });
    while ((generator = std::move(generator).resume()))
      d.add(value);
  }

  // The fastest of five runs.  Each run solves fib(n) often enough for about
  // four million values.
  template<typename Solve>
    double
    ns_per_value(int n, Solve solve, Digest& d)
    {
      const std::uint64_t values = leaves(n);
      const std::uint64_t repetitions
	= std::max<std::uint64_t>(1, (1 << 22) / values);
      double best = std::numeric_limits<double>::max();
      for (int run = 0; run < 5; ++run)
	{
	  Digest current;
	  const auto start = std::chrono::steady_clock::now();
	  for (std::uint64_t i = 0; i < repetitions; ++i)
	    solve(n, current);
	  const auto stop = std::chrono::steady_clock::now();
	  const std::chrono::duration<double, std::nano> time = stop - start;
	  best = std::min(best, time.count() / (repetitions * values));
	  d = current;
	}
      return best;
    }
}

int
main()
{
  std::printf("%5s %8s %11s %11s %9s\n",
	      "n", "values", "recursion", "generator", "relative");
  std::printf("%5s %8s %11s %11s\n", "", "", "[ns/value]", "[ns/value]");
  for (int n = 2; n <= 30; ++n)
    {
      Digest expected, produced;
      const double recursion = ns_per_value(n, solve_recursion, expected);
      const double generator = ns_per_value(n, solve_generator, produced);
      if (produced != expected)
	{
	  std::fprintf(stderr, "n = %d: the generator yields wrong values\n",
		       n);
	  return EXIT_FAILURE;
	}
      std::printf("%5d %8llu %11.2f %11.2f %9.2f\n", n,
		  static_cast<unsigned long long>(leaves(n)),
		  recursion, generator, generator / recursion);
    }
}
