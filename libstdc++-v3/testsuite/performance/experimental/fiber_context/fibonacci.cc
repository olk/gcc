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

// Compare fibers with coroutines: a generator yields the values of a recursion.
//
// fib(n) = fib(n - 1) + fib(n - 2) has F(n + 1) leaves, fib(1) == 1 and
// fib(0) == 0.  The generator yields the value of each leaf to its caller.
//
// With fiber_context, the recursion runs on one fiber, which suspends at each
// leaf.  With C++20 coroutines, each call of the recursion is a coroutine, and
// the caller resumes the innermost one.  The program prints the time per value
// for n = 2 to 30, and the time of the coroutines relative to the fiber.
//
// The generator with a fiber is from performance/fibonacci.cpp of
// Boost.Context, after "Stackful Coroutine Made Fast",
// https://photonlibos.github.io/blog/stackful-coroutine-made-fast

// Run the test single-threaded only: TEST_S

#include <experimental/fiber_context>
#include <algorithm>
#include <chrono>
#include <coroutine>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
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

  // All fibers use the same stack.  Allocating one for each of them would take
  // most of the time for a small n.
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
  solve_fiber(int n, Digest& d)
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

  // A generator.  Its coroutine can also yield another generator.  The caller
  // then resumes the coroutine of that one directly, so that a value does not
  // pass through all coroutines of the recursion.
  struct Generator
  {
    struct promise_type;
    using Handle = std::coroutine_handle<promise_type>;

    // Suspend a coroutine and resume another one.
    struct Transfer
    {
      std::coroutine_handle<> target;

      bool
      await_ready() const noexcept
      { return false; }

      std::coroutine_handle<>
      await_suspend(std::coroutine_handle<>) const noexcept
      { return target; }

      void
      await_resume() const noexcept
      { }
    };

    struct promise_type
    {
      // The first generator of the recursion.  Its promise contains the
      // current value and the coroutine to resume.
      promise_type* outermost = this;
      Handle innermost = Handle::from_promise(*this);
      unsigned value;

      // The coroutine that has yielded this generator, if any.
      Handle parent;

      Generator
      get_return_object() noexcept
      { return Generator(innermost); }

      std::suspend_always
      initial_suspend() const noexcept
      { return {}; }

      Transfer
      final_suspend() noexcept
      {
	if (!parent)
	  return { std::noop_coroutine() };
	return { outermost->innermost = parent };
      }

      std::suspend_always
      yield_value(unsigned v) noexcept
      {
	outermost->value = v;
	return {};
      }

      Transfer
      yield_value(const Generator& g) noexcept
      {
	promise_type& callee = g.handle.promise();
	callee.outermost = outermost;
	callee.parent = Handle::from_promise(*this);
	return { outermost->innermost = g.handle };
      }

      void
      return_void() const noexcept
      { }

      void
      unhandled_exception() const noexcept
      { std::terminate(); }
    };

    Handle handle;

    explicit
    Generator(Handle h) noexcept
    : handle(h)
    { }

    Generator(Generator&&) = delete;

    ~Generator()
    { handle.destroy(); }

    // Return false if there are no more values.
    bool
    next()
    {
      handle.promise().innermost.resume();
      return !handle.done();
    }

    unsigned
    value() const noexcept
    { return handle.promise().value; }
  };

  // Each call of the recursion is a coroutine.
  Generator
  fibonacci_coroutine(int n)
  {
    if (n < 2)
      {
	co_yield n;
	co_return;
      }
    co_yield fibonacci_coroutine(n - 1);
    co_yield fibonacci_coroutine(n - 2);
  }

  void
  solve_coroutine(int n, Digest& d)
  {
    Generator generator = fibonacci_coroutine(n);
    while (generator.next())
      d.add(generator.value());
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
	      "n", "values", "fiber", "coroutine", "relative");
  std::printf("%5s %8s %11s %11s\n", "", "", "[ns/value]", "[ns/value]");
  for (int n = 2; n <= 30; ++n)
    {
      Digest expected, produced;
      const double fiber = ns_per_value(n, solve_fiber, expected);
      const double coroutine = ns_per_value(n, solve_coroutine, produced);
      if (produced != expected)
	{
	  std::fprintf(stderr, "n = %d: the values are different\n", n);
	  return EXIT_FAILURE;
	}
      std::printf("%5d %8llu %11.2f %11.2f %9.2f\n", n,
		  static_cast<unsigned long long>(leaves(n)),
		  fiber, coroutine, coroutine / fiber);
    }
}
