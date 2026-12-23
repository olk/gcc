// { dg-do run { target { c++20 && fiber_switch } } }
// { dg-options "-fsanitize=address -lstdc++exp" }
// { dg-set-target-env-var ASAN_OPTIONS "detect_stack_use_after_return=1" }

// There are no false reports for programs with fibers.

#include <experimental/fiber_context>
#include <string>

using std::experimental::fiber_context;
using std::experimental::unwind;

[[gnu::noinline]] void
touch (char *p)
{
  asm volatile ("" : : "r" (p) : "memory");
}

// Suspend the fiber while there are red zones on its stack.
[[gnu::noinline]] void
suspend (fiber_context &c, int depth)
{
  char a[40];
  touch (a);
  if (depth)
    suspend (c, depth - 1);
  else
    c = std::move (c).resume ();
  a[depth] = 1;
  touch (a);
}

[[gnu::noinline]] void
fail (int depth)
{
  char a[40];
  touch (a);
  if (depth)
    fail (depth - 1);
  else
    throw std::string (100, 'x');
  touch (a);
}

alignas (16) std::byte stack[256 * 1024];

template <typename... Args>
void
test (Args &&...args)
{
  int caught = 0;
  auto entry = [&] (fiber_context &&c)
    {
      suspend (c, 5);
      try { fail (5); } catch (const std::string &) { ++caught; }
      suspend (c, 7);
      return std::move (c);
    };

  // A fiber that ends.
  fiber_context f (entry, args...);
  f = std::move (f).resume ();
  // This stack has red zones, too, and there is an exception.
  try { fail (3); } catch (const std::string &) { ++caught; }
  f = std::move (f).resume ();
  f = std::move (f).resume ();
  if (f || caught != 2)
    __builtin_abort ();

  // The stack of a fiber that did not end by itself can be used again.
  f = fiber_context (entry, args...);
  f = std::move (f).resume ();
  unwind (std::move (f));
  f = fiber_context (entry, args...);
  while (f)
    f = std::move (f).resume ();
}

int
main ()
{
  test ();
  test (std::span (stack), [] (std::span<std::byte> s)
	{
	  // The stack is not poisoned any more.
	  for (auto &b : s)
	    b = std::byte (0);
	});
}
