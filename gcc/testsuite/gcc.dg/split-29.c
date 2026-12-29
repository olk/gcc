/* The probes of -fstack-check can be beyond the end of a stack segment.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack -fstack-check -fno-stack-clash-protection" } */

#include <stdlib.h>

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

/* This reaches the end of several stack segments.  */

static void
down (int i)
{
  char buf[1000];

  if (i > 0)
    {
      use_buffer (buf);
      down (i - 1);
    }
}

/* The buffer needs a new stack segment, which is not larger than necessary.  */

static void __attribute__ ((noipa))
run (void)
{
  char buf[100000];

  use_buffer (buf);
  down (1000);
  use_buffer (buf);
}

int
main (void)
{
  /* Ask for an inaccessible page below each stack segment.  */
  if (setenv ("SPLIT_STACK_GUARD", "1", 1) != 0)
    abort ();
  __morestack_load_mmap ();
  run ();
  return 0;
}

/* { dg-warning "'-fstack-check=' and '-fsplit-stack' are mutually exclusive; disabling '-fstack-check='" "" { target *-*-* } 0 } */
