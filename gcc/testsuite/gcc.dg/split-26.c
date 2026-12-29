/* A caller can keep values in registers that a local function does not change.
   __morestack changes them when the function returns.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */
/* { dg-additional-options "-Wno-psabi" } */

#include <stdlib.h>

/* The compiler has to know which registers this function changes, so do not use
   noipa.  */

static void __attribute__ ((noinline, noclone))
switch_segment (void)
{
  char buf[2000000];

  __asm__ volatile ("" : : "r" (buf) : "memory");
}

typedef long vector __attribute__ ((vector_size (16)));

#define LIST8(M)							\
  M (0) M (1) M (2) M (3) M (4) M (5) M (6) M (7)
#define LIST16(M)							\
  LIST8 (M) M (8) M (9) M (10) M (11) M (12) M (13) M (14) M (15)
#define LIST24(M)							\
  LIST16 (M) M (16) M (17) M (18) M (19) M (20) M (21) M (22) M (23)

#define LOAD(N) TYPE x##N = before[N];
#define CHECK(N) bad |= DIFFERENT (x##N, after[N]);

/* The number of values decides whether the compiler uses the stack.  */

#define TEST1(NAME, LIST)						\
static int __attribute__ ((noipa))					\
NAME (TYPE *before, TYPE *after)					\
{									\
  int bad = 0;								\
									\
  LIST (LOAD)								\
  switch_segment ();							\
  LIST (CHECK)								\
  return bad;								\
}
#define TEST(NAME)							\
  TEST1 (NAME##8, LIST8)						\
  TEST1 (NAME##16, LIST16)						\
  TEST1 (NAME##24, LIST24)

#define DIFFERENT(A, B) ((A) != (B))
#define TYPE long
TEST (test_int)
#undef TYPE
#define TYPE double
TEST (test_double)
#undef TYPE
#undef DIFFERENT
#define DIFFERENT(A, B) ((A)[0] != (B)[0] || (A)[1] != (B)[1])
#define TYPE vector
TEST (test_vector)

#define RUN(NAME, X)							\
  if (NAME##8 (X[0], X[1]) || NAME##16 (X[0], X[1])			\
      || NAME##24 (X[0], X[1]))						\
    abort ();

long i[2][24];
double d[2][24];
vector v[2][24];

int
main (void)
{
  for (int n = 0; n < 24; ++n)
    {
      i[0][n] = i[1][n] = n + 1;
      d[0][n] = d[1][n] = n + 0.5;
      v[0][n] = v[1][n] = (vector) { n, ~n };
    }

  /* The first call allocates a segment, the second one uses it again.  */
  for (int n = 0; n < 2; ++n)
    {
      RUN (test_int, i)
      RUN (test_double, d)
      RUN (test_vector, v)
    }
  return 0;
}
