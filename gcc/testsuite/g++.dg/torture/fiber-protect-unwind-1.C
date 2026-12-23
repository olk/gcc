// { dg-do run { target c++11 } }
// { dg-additional-options "-ffiber-protect-unwind" }

// The option is for handlers that have caught the unwinding of a fiber.  Those
// that have caught an exception behave as without it.

#include <cstdlib>
#include <exception>

struct S
{
  static int live;
  S () { ++live; }
  S (const S &) { ++live; }
  ~S () { --live; }
};

int S::live;

struct T
{
  ~T () noexcept (false) { throw 1; }
};

__attribute__((noipa)) void
raise ()
{
  throw S ();
}

// Another exception leaves the handler.
__attribute__((noipa)) void
replace ()
{
  S local;
  try { raise (); }
  catch (...) { throw 2L; }
}

// The exception leaves both handlers.
__attribute__((noipa)) void
rethrow ()
{
  S local;
  try
    {
      try { raise (); }
      catch (...) { throw; }
    }
  catch (...) { throw; }
}

// The exception is caught twice, and another one leaves the inner handler.
__attribute__((noipa)) int
nested ()
{
  S local;
  try { raise (); }
  catch (...)
    {
      try
	{
	  try { throw; }
	  catch (...) { throw 2L; }
	}
      catch (long) { return S::live; }
    }
  return -1;
}

// The destructor of an exception throws when another exception leaves the
// handler.
__attribute__((noipa)) void
replace_throwing ()
{
  try { throw T (); }
  catch (...) { throw 2L; }
}

int
main ()
{
  try { replace (); std::abort (); }
  catch (long) { if (S::live != 0) std::abort (); }

  try { rethrow (); std::abort (); }
  catch (const S &) { if (S::live != 1) std::abort (); }
  if (S::live != 0)
    std::abort ();

  if (nested () != 2 || S::live != 0)
    std::abort ();

  std::set_terminate ([] { std::_Exit (0); });
  try { replace_throwing (); }
  catch (...) { }
  std::abort ();
}
