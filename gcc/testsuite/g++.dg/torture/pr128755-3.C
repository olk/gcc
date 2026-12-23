// PR tree-optimization/128755
// { dg-do run }

// The resx is reached from the store and also around it, so that the block of
// the store does not dominate it.  There is a load that does not read what was
// stored in between.

struct S
{
  void **p;
  bool q;
  int &flag;
  ~S ()
  {
    if (q)
      {
	flag = 1;
	if (*p)
	  __builtin_abort ();
      }
  }
};

__attribute__((noipa)) void
bar ()
{
  throw 1;
}

__attribute__((noipa)) void
foo (void **p, bool q, int &flag)
{
  S s = { p, q, flag };
  bar ();
}

int
main ()
{
  void *p = 0;
  int flag = 0;
  try { foo (&p, false, flag); } catch (int) {}
  if (flag)
    __builtin_abort ();
  try { foo (&p, true, flag); } catch (int) {}
  if (!flag)
    __builtin_abort ();
}
