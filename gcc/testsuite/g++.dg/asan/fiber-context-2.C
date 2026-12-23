// { dg-do run { target { c++20 && fiber_switch } } }
// { dg-options "-fsanitize=address -lstdc++exp" }
// { dg-shouldfail "asan" }

// An error on the stack of a fiber is reported.

#include <experimental/fiber_context>

using std::experimental::fiber_context;

[[gnu::noinline]] char *
hide (char *p)
{
  asm ("" : "+r" (p));
  return p;
}

int
main ()
{
  fiber_context f ([] (fiber_context &&c)
    {
      char a[16] = {};
      c = std::move (c).resume ();
      return hide (a)[16] ? fiber_context () : std::move (c);
    });
  f = std::move (f).resume ();
  f = std::move (f).resume ();
}

// { dg-output "ERROR: AddressSanitizer: stack-buffer-overflow on address.*(\n|\r\n|\r)" }
// { dg-output "READ of size 1 at .*(\n|\r\n|\r)" }
