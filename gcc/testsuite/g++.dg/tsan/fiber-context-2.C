// { dg-do run { target { c++20 && fiber_switch } } }
// { dg-options "-fsanitize=thread -lstdc++exp" }
// { dg-shouldfail "tsan" }

// A data race in a fiber is reported.

#include <experimental/fiber_context>
#include <thread>
#include "tsan_barrier.h"

using std::experimental::fiber_context;

static pthread_barrier_t barrier;

// Nothing reads this variable.
[[gnu::used]] int shared;

[[gnu::noinline]] void
write_shared ()
{
  shared = 1;
}

int
main ()
{
  barrier_init (&barrier, 2);
  std::thread t ([]
    {
      fiber_context f ([] (fiber_context &&c)
	{
	  barrier_wait (&barrier);
	  write_shared ();
	  return std::move (c);
	});
      f = std::move (f).resume ();
    });
  shared = 2;
  barrier_wait (&barrier);
  t.join ();
}

// { dg-output "WARNING: ThreadSanitizer: data race.*(\n|\r\n|\r)" }
// { dg-output ".*write_shared.*" }
