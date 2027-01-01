/* A static program can call the resolver of an ifunc symbol before the thread
   pointer is set.  The resolver must not check the stack then.  The stack
   protector also needs the thread pointer on some targets.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target static } */
/* { dg-require-ifunc "" } */
/* { dg-options "-O2 -fno-stack-protector -fsplit-stack -static" } */

#include <stdlib.h>

/* The compiler writes the resolver of a function with several versions.  */

#if defined __aarch64__
# define VERSIONS __attribute__ ((target_clones ("default", "sve2")))
#elif defined __i386__ || defined __x86_64__
# define VERSIONS __attribute__ ((target_clones ("default", "avx2")))
#elif defined __loongarch__
# define VERSIONS __attribute__ ((target_clones ("default", "lasx")))
#elif defined __riscv
# define VERSIONS __attribute__ ((target_clones ("default", "arch=+zba")))
#else
# define VERSIONS
#endif

typedef int func (int);

VERSIONS int
twice (int a)
{
  return a * 2;
}

static int
next (int a)
{
  return a + 1;
}

static volatile int size = 100;

static inline void __attribute__ ((always_inline))
use_buffer (char *buf)
{
  __asm__ volatile ("" : : "r" (buf) : "memory");
}

/* This function is no resolver, although it does the same as the next one.  */

func *
get_next (void)
{
  char buf[1000];

  use_buffer (buf);
  return next;
}

static func *
resolve_next1 (void)
{
  char buf[1000];

  use_buffer (buf);
  return next;
}

func next1 __attribute__ ((ifunc ("resolve_next1")));

static func *
resolve_next2 (void)
{
  char buf[size];

  use_buffer (buf);
  return next;
}

func next2 __attribute__ ((ifunc ("resolve_next2")));

int
main (void)
{
  if (twice (2) != 4 || next1 (1) != 2 || next2 (2) != 3
      || get_next () (3) != 4)
    abort ();
  return 0;
}
