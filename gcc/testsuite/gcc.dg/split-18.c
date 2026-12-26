/* Create a thread in a static program.  The program must contain all functions
   of the thread library that libgcc calls for this.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target pthread_h } */
/* { dg-require-effective-target static } */
/* { dg-options "-pthread -fsplit-stack -static" } */

#include <pthread.h>
#include <stdlib.h>

#if defined __GLIBC__ && !__GLIBC_PREREQ (2, 34)

/* The thread library is not a part of libc.  libgcc only has weak references
   to it, which do not extract anything from a static library.  */

int
main (void)
{
  return 0;
}

#else

/* Use a noinline function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noinline))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* The thread needs more stack segments, which are released when it ends.  */

static void __attribute__ ((noinline))
down (int i)
{
  char buf[10000];

  use_buffer (buf);
  if (i > 0)
    down (i - 1);
  use_buffer (buf);
}

static void *
thread_routine (void *arg)
{
  down (100);
  return arg;
}

int
main (void)
{
  pthread_t tid;
  void *res;

  if (pthread_create (&tid, NULL, thread_routine, &tid) != 0
      || pthread_join (tid, &res) != 0
      || res != &tid)
    abort ();
  return 0;
}

#endif
