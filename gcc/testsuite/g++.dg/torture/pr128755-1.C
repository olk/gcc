// PR tree-optimization/128755
// { dg-do run }

// The unwinding leaves foo behind ~S, and the caller reads what ~S wrote.

bool done;

struct S
{
  void *p;
  ~S () { done = true; if (p) __builtin_abort (); }
};

__attribute__((noipa)) void
bar ()
{
  throw 1;
}

__attribute__((noipa)) void
foo (void *p)
{
  S s = { p };
  bar ();
}

int
main ()
{
  try { foo (0); } catch (int) {}
  if (!done)
    __builtin_abort ();
}
