/* The prologue of a variadic function has no free register for the address of
   the arguments on the stack if the function also has a static chain and probes
   the stack.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-std=gnu23 -O2 -mno-app-regs -fstack-clash-protection -frename-registers -fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

/* A buffer of the first size needs probes in a loop, and one of the second size
   also a new stack segment.  */
#define LARGE 100000
#define HUGE 2000000

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* The arguments are N, N + 1, ...  */

static int __attribute__ ((noipa))
check (long n, va_list ap)
{
  for (int i = 0; i < 12; ++i)
    if (va_arg (ap, long) != n + i)
      return 0;
  return 1;
}

#define LIST(N)								\
  (N) + 0L, (N) + 1L, (N) + 2L, (N) + 3L, (N) + 4L, (N) + 5L,		\
  (N) + 6L, (N) + 7L, (N) + 8L, (N) + 9L, (N) + 10L, (N) + 11L

/* All registers for arguments, some of them, or none are left for unnamed
   arguments.  */

#define TEST(NAME, SIZE)						\
static void __attribute__ ((noipa))					\
NAME (long x)								\
{									\
  long y = x + 1;							\
									\
  int __attribute__ ((noipa))						\
  none (...)								\
  {									\
    char buf[SIZE];							\
    va_list ap;								\
									\
    use_buffer (buf);							\
    va_start (ap);							\
    int res = check (y, ap);						\
    va_end (ap);							\
    return res;								\
  }									\
									\
  int __attribute__ ((noipa))						\
  two (long a, long b, ...)						\
  {									\
    char buf[SIZE];							\
    va_list ap;								\
									\
    use_buffer (buf);							\
    va_start (ap);							\
    int res = check (y + a + b, ap);					\
    va_end (ap);							\
    return res;								\
  }									\
									\
  int __attribute__ ((noipa))						\
  eight (long a, long b, long c, long d, long e, long f, long g, long h, \
	 ...)								\
  {									\
    char buf[SIZE];							\
    va_list ap;								\
									\
    use_buffer (buf);							\
    va_start (ap);							\
    int res = check (y + a + b + c + d + e + f + g + h, ap);		\
    va_end (ap);							\
    return res;								\
  }									\
									\
  if (!none (LIST (y))							\
      || !two (1, 2, LIST (y + 3))					\
      || !eight (1, 2, 3, 4, 5, 6, 7, 8, LIST (y + 36)))		\
    abort ();								\
}

TEST (small, 16)
TEST (large, LARGE)
TEST (huge, HUGE)

/* A leaf function has no register window.  */

static long __attribute__ ((noipa))
leaf (int n, ...)
{
  va_list ap;
  long res = 0;

  va_start (ap);
  for (int i = 0; i < n; ++i)
    res += va_arg (ap, long);
  va_end (ap);
  return res;
}

/* The address must not replace the first argument.  */

static int __attribute__ ((noipa))
first (volatile long a, ...)
{
  va_list ap;

  va_start (ap);
  int res = a == 5 && check (6, ap);
  va_end (ap);
  return res;
}

int
main (void)
{
  small (10);
  large (20);
  huge (30);
  if (leaf (12, LIST (1)) != 78 || !first (5, LIST (6)))
    abort ();
  return 0;
}
