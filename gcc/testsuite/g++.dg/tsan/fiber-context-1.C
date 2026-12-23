// { dg-do run { target { c++20 && fiber_switch } } }
// { dg-options "-fsanitize=thread -lstdc++exp" }

// There are no false reports for programs with fibers: a switch synchronizes,
// and each fiber has its own stack of function calls.

#include <experimental/fiber_context>
#include <thread>

using std::experimental::fiber_context;

[[gnu::noinline]] void
suspend (fiber_context &c, int depth, int &shared)
{
  ++shared;
  if (depth)
    suspend (c, depth - 1, shared);
  else
    c = std::move (c).resume ();
  ++shared;
}

void
run (fiber_context f, int &shared)
{
  while (f)
    {
      ++shared;
      f = std::move (f).resume ();
    }
}

int
main ()
{
  int shared = 0;
  auto entry = [&] (fiber_context &&c)
    {
      for (int i = 0; i < 100; ++i)
	suspend (c, i % 5, shared);
      return std::move (c);
    };
  run (fiber_context (entry), shared);

  // Another thread can start a fiber that has not run yet.
  fiber_context f (entry);
  std::thread t ([&] { run (std::move (f), shared); });
  t.join ();
  if (shared == 0)
    __builtin_abort ();
}
