/* The gold linker changes the stack check of functions that call code without
   split stacks, so that there is enough stack for this code.  It rejects
   functions whose check it does not recognize.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target gold_split_stack } */
/* { dg-skip-if "gold rejects long address mode" { *-*-* } { "-maddress-mode=long" } { "" } } */
/* { dg-skip-if "gold rejects the large code model" { powerpc64le-*-* } { "-mcmodel=large" } { "" } } */
/* { dg-options "-O2 -fsplit-stack -fuse-ld=gold" } */
/* { dg-additional-options "-fcf-protection=none" { target i?86-*-* x86_64-*-* } } */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/* These functions pass their arguments in the registers that other functions
   can use for the check.  */
#ifdef __i386__
# define FASTCALL __attribute__ ((fastcall))
#else
# define FASTCALL
#endif

/* The size of the frame decides how the check looks.  */

#define DEFINE(SIZE)					\
static int __attribute__ ((noipa))			\
fixed_##SIZE (int a)					\
{							\
  char buf[SIZE];					\
  return snprintf (buf, SIZE, "%d", a);			\
}							\
							\
static int FASTCALL __attribute__ ((noipa))		\
fastcall_##SIZE (int a, int b)				\
{							\
  char buf[SIZE];					\
  return snprintf (buf, SIZE, "%d%d", a, b);		\
}							\
							\
static int __attribute__ ((noipa))			\
variadic_##SIZE (const char *format, ...)		\
{							\
  char buf[SIZE];					\
  va_list ap;						\
  int res;						\
							\
  va_start (ap, format);				\
  res = vsnprintf (buf, SIZE, format, ap);		\
  va_end (ap);						\
  return res;						\
}

DEFINE (20)
DEFINE (300)
DEFINE (2000)
DEFINE (40000)
DEFINE (200000)

/* This needs no frame if the call becomes a jump.  */

static char * __attribute__ ((noipa))
no_frame (const char *name)
{
  return getenv (name);
}

#define TEST(SIZE)					\
  if (fixed_##SIZE (12) != 2				\
      || fastcall_##SIZE (12, 345) != 5			\
      || variadic_##SIZE ("%d%d", 1, 23) != 3)		\
    abort ()

int
main (void)
{
  TEST (20);
  TEST (300);
  TEST (2000);
  TEST (40000);
  TEST (200000);
  if (no_frame ("a variable that does not exist"))
    abort ();
  return 0;
}
