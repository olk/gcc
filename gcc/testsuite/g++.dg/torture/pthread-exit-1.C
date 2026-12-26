// pthread_exit unwinds the stack and runs the cleanups of all functions.
// { dg-do run { target { *-*-linux-gnu* && pthread } } }
// { dg-additional-options "-pthread" }

#include <pthread.h>
#include <stdlib.h>

static int destroyed;

// The destructor must not let an exception escape, so the functions with a
// cleanup need the personality function of C++.  With LTO, this is not the
// case for functions that only have simple cleanups.

static void __attribute__ ((noipa))
note (int i)
{
  if (i == 0)
    throw 1;
  destroyed = destroyed * 10 + i;
}

struct S
{
  int i;
  ~S () { note (i); }
};

static void __attribute__ ((noipa))
f (int i)
{
  S s = { i };
  if (i == 1)
    pthread_exit (0);
  f (i - 1);
}

static void *
run (void *)
{
  f (4);
  return 0;
}

int
main ()
{
  pthread_t t;

  if (pthread_create (&t, 0, run, 0) != 0 || pthread_join (t, 0) != 0)
    abort ();
  if (destroyed != 1234)
    abort ();
  return 0;
}
