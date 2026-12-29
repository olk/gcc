/* A signal can arrive while __morestack leaves a stack segment.  If the handler
   needs a new segment, it must not get the one that is still in use.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target pthread_h } */
/* { dg-options "-O2 -pthread -fsplit-stack" } */

#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

static pthread_t main_thread;
static volatile sig_atomic_t handled;
static volatile int stop;

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf, int c, size_t size)
{
  __builtin_memset (buf, c, size);
}

static void
handler (int sig __attribute__ ((unused)))
{
  char buf[2000];

  use_buffer (buf, 0x55, sizeof (buf));
  handled = handled + 1;
}

/* Send one signal after the other.  */

static void *
send_signals (void *arg)
{
  while (!stop)
    {
      int n = handled;

      pthread_kill (main_thread, SIGUSR1);
      while (handled == n && !stop)
	;
    }
  return arg;
}

/* Switch to a new stack segment, even if gold has made main ask for a large
   one.  */

static int __attribute__ ((noipa))
switch_segment (int i)
{
  char buf[2000000];

  use_buffer (buf, i, 16);
  return buf[1] + 1;
}

int
main (void)
{
  struct sigaction sa;
  pthread_t tid;
  int i = 0;

  memset (&sa, 0, sizeof (sa));
  sa.sa_handler = handler;
  main_thread = pthread_self ();
  if (sigaction (SIGUSR1, &sa, NULL) != 0
      || pthread_create (&tid, NULL, send_signals, NULL) != 0)
    abort ();
  while (handled < 5000 && i < 5000000)
    {
      if (switch_segment (1) != 2)
	abort ();
      ++i;
    }
  stop = 1;
  if (pthread_join (tid, NULL) != 0)
    abort ();
  return 0;
}
