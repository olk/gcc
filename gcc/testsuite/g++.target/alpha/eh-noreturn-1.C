/* { dg-do run } */
/* { dg-options "-O0" } */

/* The landing pad follows a call to a function that does not return.  The
   linker must not take the load of the GP in the landing pad for the one that
   follows other calls and is not necessary if the function uses the same
   GP.  */

int destroyed;

struct S
{
  ~S ();
};

__attribute__ ((noinline))
S::~S ()
{
  destroyed++;
}

[[noreturn]] __attribute__ ((noinline))
void
die (int i)
{
  throw i;
}

__attribute__ ((noinline))
void
f (int i)
{
  S s;
  die (i);
}

int
main ()
{
  try
    {
      f (3);
    }
  catch (int i)
    {
      return !(i == 3 && destroyed == 1);
    }
  return 2;
}
