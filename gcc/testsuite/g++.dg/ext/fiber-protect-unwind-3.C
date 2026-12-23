// { dg-do compile { target c++26 } }
// { dg-options "-ffiber-protect-unwind" }

// Handlers in constant expressions.

constexpr int
foo (int i)
{
  try
    {
      try { throw 1; }
      catch (...)
	{
	  if (i == 1)
	    throw 2L;
	  if (i == 2)
	    throw;
	}
    }
  catch (long l) { return l; }
  catch (int j) { return 10 + j; }
  return 0;
}

static_assert (foo (0) == 0);
static_assert (foo (1) == 2);
static_assert (foo (2) == 11);

constexpr int
bar ()
{
  try { throw 1; }
  catch (...) { throw 2L; }
}

constexpr int i = bar ();	// { dg-error "uncaught exception" }
