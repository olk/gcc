// { dg-do run { target c++11 } }

// Both handlers of bar end with a call of __cxa_end_catch.  The one in the first
// handler cannot throw, but the other one does: it destroys S.

struct S
{
  ~S () noexcept (false) { throw 1; }
};

int handled;

__attribute__((noipa)) void
handle (int i)
{
  handled = i;
}

__attribute__((noipa)) void
foo ()
{
  throw S ();
}

__attribute__((noipa)) void
bar ()
{
  try { foo (); }
  catch (int) { handle (1); }
  catch (...) { handle (2); }
  handle (3);
}

int
main ()
{
  try { bar (); }
  catch (int) { }
  if (handled != 2)
    __builtin_abort ();
}
