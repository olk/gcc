// PR tree-optimization/128755
// { dg-do run }

// The two calls of abort are merged, and both stores reach only the PHI node in
// front of it.

bool done;

struct S
{
  void *p;
  ~S () { done = true; if (p) __builtin_abort (); }
};

__attribute__((noipa, noreturn)) void
bar (int i)
{
  throw i;
}

__attribute__((noipa)) void
foo (void *p, void *q, int a)
{
  if (a)
    {
      S s = { p };
      bar (1);
    }
  else
    {
      S s = { q };
      bar (2);
    }
}

int
main ()
{
  for (int a = 0; a < 2; ++a)
    {
      done = false;
      try { foo (0, 0, a); } catch (int) {}
      if (!done)
	__builtin_abort ();
    }
}
