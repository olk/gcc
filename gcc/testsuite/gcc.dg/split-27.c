/* The space at the end of a stack segment must be large enough for
   pthread_exit, which has no split stack.  */
/* This test uses fork.  */
/* { dg-do run { target *-*-linux* *-*-gnu* *-*-solaris* *-*-darwin* } } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target pthread } */
/* { dg-options "-pthread -fsplit-stack" } */

#include <pthread.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main (void);

/* This function of libgcc reads the environment when the program starts.  */
extern void __morestack_load_mmap (void)
  __attribute__ ((no_split_stack, visibility ("hidden")));

/* Use a noinline function to ensure that the buffer is not removed from
   the stack.  */
static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* Recursive functions with different frames, to reach different positions at
   the end of the segment.  */

#define DOWN(SIZE)							\
static void								\
down##SIZE (int i)							\
{									\
  char buf[SIZE];							\
									\
  use_buffer (buf);							\
  if (i == 0)								\
    pthread_exit (&main);						\
  down##SIZE (i - 1);							\
  use_buffer (buf);							\
}

DOWN (100)
DOWN (120)
DOWN (140)
DOWN (160)
DOWN (180)
DOWN (200)
DOWN (220)
DOWN (240)
DOWN (500)
DOWN (900)

#define ENTRY(SIZE) { down##SIZE, SIZE }

static const struct
{
  void (*fn) (int);
  int size;
} down[] =
{
  ENTRY (100), ENTRY (120), ENTRY (140), ENTRY (160), ENTRY (180),
  ENTRY (200), ENTRY (220), ENTRY (240), ENTRY (500), ENTRY (900)
};

static size_t n;
static int depth;

/* The buffer does not fit on the initial stack segment.  */

static void *
thread (void *arg)
{
  char buf[100000];

  use_buffer (buf);
  down[n].fn (depth);
  use_buffer (buf);
  return arg;
}

int
main (void)
{
  /* Ask for an inaccessible page below each stack segment.  */
  if (setenv ("SPLIT_STACK_GUARD", "1", 1) != 0)
    abort ();
  __morestack_load_mmap ();

  /* The size of a segment is rounded up to a multiple of the page size, so this
     reaches the end if a page has 4096 bytes.  */
  for (n = 0; n < sizeof (down) / sizeof (down[0]); ++n)
    for (depth = 0; depth <= 4096 / down[n].size; ++depth)
      {
	/* The first call in a process needs the most space.  */
	pid_t pid = fork ();
	int status;

	if (pid == 0)
	  {
	    pthread_t t;
	    void *res;

	    if (pthread_create (&t, NULL, thread, NULL) != 0
		|| pthread_join (t, &res) != 0)
	      _exit (1);
	    _exit (res != &main);
	  }
	if (pid < 0 || waitpid (pid, &status, 0) != pid || status != 0)
	  abort ();
      }
  return 0;
}
