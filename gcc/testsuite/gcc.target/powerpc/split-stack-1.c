/* pthread_exit unwinds the stack through __morestack.  The caller of
   __morestack is PC-relative code, which does not maintain r2.  */
/* { dg-do run { target { powerpc64le-*-* && power10_hw } } } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target pthread_h } */
/* { dg-options "-O2 -mcpu=power10 -mcmodel=medium -fsplit-stack -fexceptions -pthread" } */
/* { dg-skip-if "incompatible with -mcmodel=medium" { *-*-* } { "-mminimal-toc" } { "" } } */

#include <pthread.h>
#include <stdlib.h>

static int cleaned;

static void
clean (int *p)
{
  cleaned = *p;
}

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* This leaves a stack segment that is larger than f needs, so that there also
   is enough space for pthread_exit.  */

static void __attribute__ ((noipa))
big (void)
{
  char buf[2000000];

  use_buffer (buf);
}

/* The frame is so large that this function needs a new stack segment.  With
   gold, a small function would also get one, but not with GNU ld.  */

static void __attribute__ ((noipa))
f (void)
{
  char buf[1000000];

  use_buffer (buf);
  pthread_exit (NULL);
}

/* The cleanup runs after the unwinder has left the stack segment of f.  */

static void *
thread_routine (void *arg)
{
  int i __attribute__ ((cleanup (clean))) = 1;

  big ();
  f ();
  return arg;
}

int
main (void)
{
  pthread_t tid;

  if (pthread_create (&tid, NULL, thread_routine, NULL) != 0
      || pthread_join (tid, NULL) != 0
      || !cleaned)
    abort ();
  return 0;
}
