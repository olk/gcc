/* Variadic functions must find their arguments on the old stack segment, also if
   they read only some of the argument registers, if a part of a named argument
   is on the stack, or if there is no named argument.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -std=gnu23 -fsplit-stack" } */

#include <stdarg.h>
#include <stdlib.h>

#define NOIPA __attribute__ ((noipa))

/* A buffer of the first size needs a new stack segment.  */
enum { LARGE = 2000000, SMALL = 100 };

static void NOIPA
use_buffer (char *buf)
{
  buf[0] = '\0';
}

struct pair
{
  long x, y;
};

/* After 3, 5 or 7 arguments of type long, only the first member of a struct
   pair is in a register on CPUs that have 4, 6 or 8 registers for
   arguments.  */

#define PARAMS1 long a1
#define PARAMS3 PARAMS1, long a2, long a3
#define PARAMS5 PARAMS3, long a4, long a5
#define PARAMS7 PARAMS5, long a6, long a7
#define ARGS1 1
#define ARGS3 ARGS1, 2, 3
#define ARGS5 ARGS3, 4, 5
#define ARGS7 ARGS5, 6, 7
#define RIGHT1 (a1 == 1)
#define RIGHT3 (RIGHT1 && a2 == 2 && a3 == 3)
#define RIGHT5 (RIGHT3 && a4 == 4 && a5 == 5)
#define RIGHT7 (RIGHT5 && a6 == 6 && a7 == 7)
#define RIGHT_PAIR (s.x == 8 && s.y == 9)

/* The second argument is the last named argument, if there is one.  */
#define START(SIZE, ...)						\
  char buf[SIZE];							\
  va_list ap;								\
									\
  use_buffer (buf);							\
  va_start (ap __VA_OPT__ (,) __VA_ARGS__)

/* The compiler sees that va_arg reads only one or two registers.  */

#define FEW(N, SIZE)							\
static long NOIPA							\
one##N##_##SIZE (PARAMS##N, ...)					\
{									\
  START (SIZE, a##N);							\
  long res = va_arg (ap, long);						\
  va_end (ap);								\
  return RIGHT##N ? res : -1;						\
}									\
									\
static long NOIPA							\
two##N##_##SIZE (PARAMS##N, ...)					\
{									\
  START (SIZE, a##N);							\
  long res = va_arg (ap, int);						\
  res += 10 * va_arg (ap, long);					\
  va_end (ap);								\
  return RIGHT##N ? res : -1;						\
}

/* A named argument is split between a register and the stack.  */

#define SPLIT(N, SIZE)							\
static long NOIPA							\
split##N##_##SIZE (PARAMS##N, struct pair s, long double t, ...)	\
{									\
  START (SIZE, t);							\
  long res = 0;								\
  for (int i = 0; i < 4; ++i)						\
    res = res * 10 + va_arg (ap, int);					\
  va_end (ap);								\
  return RIGHT##N && RIGHT_PAIR && t == 10 ? res : -1;			\
}									\
									\
static long NOIPA							\
last##N##_##SIZE (PARAMS##N, struct pair s, ...)			\
{									\
  START (SIZE, s);							\
  long res = va_arg (ap, int);						\
  if (va_arg (ap, long double) != 2.5L)					\
    return -2;								\
  res += 10 * va_arg (ap, int);						\
  va_end (ap);								\
  return RIGHT##N && RIGHT_PAIR ? res : -1;				\
}

/* There is no named argument.  The second function gets the address of its
   result.  */

struct result
{
  long x[5];
};

#define NONE(SIZE)							\
static long NOIPA							\
none_##SIZE (...)							\
{									\
  START (SIZE);								\
  long res = va_arg (ap, int);						\
  res += 10 * va_arg (ap, long);					\
  va_end (ap);								\
  return res;								\
}									\
									\
static struct result NOIPA						\
none_struct_##SIZE (...)						\
{									\
  START (SIZE);								\
  struct result res = { { 0 } };					\
  for (int i = 0; i < 9; ++i)						\
    res.x[i % 5] += va_arg (ap, long);					\
  va_end (ap);								\
  return res;								\
}

static void NOIPA
check_struct (struct result r)
{
  if (r.x[0] != 7 || r.x[1] != 9 || r.x[2] != 11 || r.x[3] != 13
      || r.x[4] != 5)
    abort ();
}

#define CHECK(COND) if (!(COND)) abort ()

#define CHECK_FEW(N, SIZE)						\
  CHECK (one##N##_##SIZE (ARGS##N, 23L, 4L, 5L, 6L, 7L, 8L, 9L) == 23);	\
  CHECK (two##N##_##SIZE (ARGS##N, 2, 3L, 4L, 5L, 6L, 7L, 8L, 9L) == 32)

#define CHECK_SPLIT(N, SIZE)						\
  CHECK (split##N##_##SIZE (ARGS##N, s, 10, 1, 2, 3, 4) == 1234);	\
  CHECK (last##N##_##SIZE (ARGS##N, s, 1, 2.5L, 3) == 31)

#define DEFINE(SIZE)							\
FEW (1, SIZE)								\
FEW (3, SIZE)								\
FEW (5, SIZE)								\
FEW (7, SIZE)								\
SPLIT (3, SIZE)								\
SPLIT (5, SIZE)								\
SPLIT (7, SIZE)								\
NONE (SIZE)								\
									\
static void NOIPA							\
check_##SIZE (void)							\
{									\
  struct pair s = { 8, 9 };						\
									\
  CHECK_FEW (1, SIZE);							\
  CHECK_FEW (3, SIZE);							\
  CHECK_FEW (5, SIZE);							\
  CHECK_FEW (7, SIZE);							\
  CHECK_SPLIT (3, SIZE);						\
  CHECK_SPLIT (5, SIZE);						\
  CHECK_SPLIT (7, SIZE);						\
  CHECK (none_##SIZE (1, 2L) == 21);					\
  check_struct (none_struct_##SIZE (1L, 2L, 3L, 4L, 5L, 6L, 7L, 8L,	\
				    9L));				\
}

DEFINE (LARGE)
DEFINE (SMALL)

int
main (void)
{
  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      check_LARGE ();
      check_SMALL ();
    }
  return 0;
}
