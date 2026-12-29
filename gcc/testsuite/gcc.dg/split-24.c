/* Arguments and results of all kinds, the static chain and the call-saved
   registers must survive when a function switches to a new stack segment.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack" } */
/* { dg-additional-options "-Wno-psabi" } */

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/* A buffer of this size needs a new stack segment, even if gold has made main
   ask for a large one.  */
#define SIZE 2000000

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

#define CHECK(COND) do { if (!(COND)) abort (); } while (0)

typedef int vector __attribute__ ((vector_size (16)));
struct small { char a[3]; };
struct medium { long long a; int b; };
struct floats { float a, b, c, d; };
struct doubles { double a, b; };
struct mixed { double a; int b; };
struct large { int a[40]; };

/* Functions that return their argument.  */

#define SAME(NAME, TYPE)						\
static TYPE __attribute__ ((noipa))					\
NAME (TYPE x)								\
{									\
  char buf[SIZE];							\
									\
  use_buffer (buf);							\
  return x;								\
}									\
									\
static void __attribute__ ((noipa))					\
test_##NAME (void)							\
{									\
  TYPE x;								\
  TYPE y;								\
									\
  memset (&x, 0, sizeof (x));						\
  memset (&y, 0, sizeof (y));						\
  for (int i = 0; i < 3; ++i)						\
    {									\
      memset (&x, 0x31 + i, sizeof (x));				\
      y = NAME (x);							\
      CHECK (memcmp (&x, &y, sizeof (x)) == 0);				\
    }									\
}

SAME (same_char, char)
SAME (same_int, int)
SAME (same_long, long)
SAME (same_long_long, long long)
SAME (same_pointer, void *)
SAME (same_float, float)
SAME (same_double, double)
SAME (same_vector, vector)
SAME (same_small, struct small)
SAME (same_floats, struct floats)
SAME (same_doubles, struct doubles)
SAME (same_large, struct large)
#ifdef __SIZEOF_INT128__
SAME (same_int128, __int128)
#endif

/* These types can have padding.  */

static long double __attribute__ ((noipa))
same_long_double (long double x)
{
  char buf[SIZE];

  use_buffer (buf);
  return x;
}

static _Complex float __attribute__ ((noipa))
same_complex_float (_Complex float x)
{
  char buf[SIZE];

  use_buffer (buf);
  return x;
}

static _Complex double __attribute__ ((noipa))
same_complex_double (_Complex double x)
{
  char buf[SIZE];

  use_buffer (buf);
  return x;
}

static _Complex long double __attribute__ ((noipa))
same_complex_long_double (_Complex long double x)
{
  char buf[SIZE];

  use_buffer (buf);
  return x;
}

static struct medium __attribute__ ((noipa))
same_medium (struct medium x)
{
  char buf[SIZE];

  use_buffer (buf);
  return x;
}

static struct mixed __attribute__ ((noipa))
same_mixed (struct mixed x)
{
  char buf[SIZE];

  use_buffer (buf);
  return x;
}

static void __attribute__ ((noipa))
test_padded (void)
{
  for (int i = 1; i < 4; ++i)
    {
      long double e = i / 3.0L;
      _Complex float cf = i + 0.5f + 2.5if;
      _Complex double cd = i + 0.25 + 3.75i;
      _Complex long double ce = i / 7.0L + 5.0Li / 3.0L;
      struct medium m = { 0x123456789abcdefLL * i, i };
      struct mixed x = { i + 0.125, -i };

      CHECK (same_long_double (e) == e);
      CHECK (same_complex_float (cf) == cf);
      CHECK (same_complex_double (cd) == cd);
      CHECK (same_complex_long_double (ce) == ce);
      m = same_medium (m);
      CHECK (m.a == 0x123456789abcdefLL * i && m.b == i);
      x = same_mixed (x);
      CHECK (x.a == i + 0.125 && x.b == -i);
    }
}

/* More arguments than there are registers for them.  */

static void __attribute__ ((noipa))
many (int i1, double d1, long long l1, float f1, vector v1, struct small s1,
      int i2, double d2, long long l2, float f2, vector v2, struct floats s2,
      int i3, double d3, long long l3, float f3, vector v3, struct large s3,
      int i4, double d4, long long l4, float f4, vector v4, struct mixed s4,
      int i5, double d5, long long l5, float f5, vector v5, long double e5)
{
  char buf[SIZE];

  use_buffer (buf);
  CHECK (i1 == 1 && i2 == 2 && i3 == 3 && i4 == 4 && i5 == 5);
  CHECK (d1 == 1.5 && d2 == 2.5 && d3 == 3.5 && d4 == 4.5 && d5 == 5.5);
  CHECK (l1 == 1LL << 41 && l2 == 1LL << 42 && l3 == 1LL << 43
	 && l4 == 1LL << 44 && l5 == 1LL << 45);
  CHECK (f1 == 0.1f && f2 == 0.2f && f3 == 0.3f && f4 == 0.4f && f5 == 0.5f);
  for (int i = 0; i < 4; ++i)
    CHECK (v1[i] == 10 + i && v2[i] == 20 + i && v3[i] == 30 + i
	   && v4[i] == 40 + i && v5[i] == 50 + i);
  CHECK (s1.a[0] == 1 && s1.a[1] == 2 && s1.a[2] == 3);
  CHECK (s2.a == 1.0f && s2.b == 2.0f && s2.c == 3.0f && s2.d == 4.0f);
  for (int i = 0; i < 40; ++i)
    CHECK (s3.a[i] == i);
  CHECK (s4.a == 6.5 && s4.b == 6);
  CHECK (e5 == 7.0L / 3.0L);
}

static void __attribute__ ((noipa))
test_many (void)
{
  struct small s1 = { { 1, 2, 3 } };
  struct floats s2 = { 1.0f, 2.0f, 3.0f, 4.0f };
  struct large s3;
  struct mixed s4 = { 6.5, 6 };

  for (int i = 0; i < 40; ++i)
    s3.a[i] = i;
  for (int i = 0; i < 2; ++i)
    many (1, 1.5, 1LL << 41, 0.1f, (vector) { 10, 11, 12, 13 }, s1,
	  2, 2.5, 1LL << 42, 0.2f, (vector) { 20, 21, 22, 23 }, s2,
	  3, 3.5, 1LL << 43, 0.3f, (vector) { 30, 31, 32, 33 }, s3,
	  4, 4.5, 1LL << 44, 0.4f, (vector) { 40, 41, 42, 43 }, s4,
	  5, 5.5, 1LL << 45, 0.5f, (vector) { 50, 51, 52, 53 }, 7.0L / 3.0L);
}

/* Variadic functions find their arguments on the old segment, also those that
   were passed in registers.  */

static void __attribute__ ((noipa))
read_list (int n, va_list ap)
{
  char buf[SIZE];

  use_buffer (buf);
  for (int i = 0; i < n; ++i)
    {
      CHECK (va_arg (ap, int) == i);
      CHECK (va_arg (ap, double) == i + 0.5);
      CHECK (va_arg (ap, long long) == (long long) i << 40);
      CHECK (va_arg (ap, struct mixed).b == i);
      CHECK (va_arg (ap, long double) == i / 3.0L);
    }
}

#define VARIADIC(NAME, PARAMS, LAST)					\
static void __attribute__ ((noipa))					\
NAME PARAMS								\
{									\
  char buf[SIZE];							\
  va_list ap, aq;							\
									\
  use_buffer (buf);							\
  va_start (ap, LAST);							\
  va_copy (aq, ap);							\
  read_list (n, ap);							\
  read_list (n, aq);							\
  va_end (aq);								\
  va_end (ap);								\
}

VARIADIC (variadic1, (int n, ...), n)
VARIADIC (variadic2, (double d, int n, ...), n)
VARIADIC (variadic3, (struct large x, long double e, int n, ...), n)
VARIADIC (variadic4, (int a, int b, int c, int d, int e, int f, int g, int h,
		      int i, int j, int n, ...), n)

#define LIST(N)								\
  (N), (N) + 0.5, (long long) (N) << 40, (struct mixed) { 0.5, (N) },	\
  (N) / 3.0L

static void __attribute__ ((noipa))
test_variadic (void)
{
  struct large x = { { 0 } };

  for (int i = 0; i < 2; ++i)
    {
      variadic1 (4, LIST (0), LIST (1), LIST (2), LIST (3));
      variadic1 (0);
      variadic2 (1.0, 4, LIST (0), LIST (1), LIST (2), LIST (3));
      variadic3 (x, 1.0L, 4, LIST (0), LIST (1), LIST (2), LIST (3));
      variadic4 (0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		 4, LIST (0), LIST (1), LIST (2), LIST (3));
    }
}

/* A nested function gets the frame of the outer one in the static chain.  */

static void __attribute__ ((noipa))
test_nested (int x)
{
  int y = x + 1;

  int __attribute__ ((noipa))
  inner (int a, int b, int c, int d, int e, int f, int g, int h, int i)
  {
    char buf[SIZE];

    use_buffer (buf);
    return x + y + a + b + c + d + e + f + g + h + i;
  }

  CHECK (inner (1, 2, 3, 4, 5, 6, 7, 8, 9) == 2 * x + 46);
}

/* The caller has many values in registers during the call.  */

static void __attribute__ ((noipa))
switch_segment (void)
{
  char buf[SIZE];

  use_buffer (buf);
}

static void __attribute__ ((noipa))
test_saved (long x, double y)
{
#define KEEP(REG) __asm__ ("" : "+g" (REG))
  long i0 = x + 1, i1 = x + 2, i2 = x + 3, i3 = x + 4, i4 = x + 5, i5 = x + 6;
  long i6 = x + 7, i7 = x + 8, i8 = x + 9, i9 = x + 10, i10 = x + 11;
  double d0 = y + 1, d1 = y + 2, d2 = y + 3, d3 = y + 4, d4 = y + 5;
  double d5 = y + 6, d6 = y + 7, d7 = y + 8, d8 = y + 9, d9 = y + 10;
  KEEP (i0); KEEP (i1); KEEP (i2); KEEP (i3); KEEP (i4); KEEP (i5);
  KEEP (i6); KEEP (i7); KEEP (i8); KEEP (i9); KEEP (i10);
  KEEP (d0); KEEP (d1); KEEP (d2); KEEP (d3); KEEP (d4);
  KEEP (d5); KEEP (d6); KEEP (d7); KEEP (d8); KEEP (d9);

  switch_segment ();

  KEEP (i0); KEEP (i1); KEEP (i2); KEEP (i3); KEEP (i4); KEEP (i5);
  KEEP (i6); KEEP (i7); KEEP (i8); KEEP (i9); KEEP (i10);
  KEEP (d0); KEEP (d1); KEEP (d2); KEEP (d3); KEEP (d4);
  KEEP (d5); KEEP (d6); KEEP (d7); KEEP (d8); KEEP (d9);
  CHECK (i0 == x + 1 && i1 == x + 2 && i2 == x + 3 && i3 == x + 4
	 && i4 == x + 5 && i5 == x + 6 && i6 == x + 7 && i7 == x + 8
	 && i8 == x + 9 && i9 == x + 10 && i10 == x + 11);
  CHECK (d0 == y + 1 && d1 == y + 2 && d2 == y + 3 && d3 == y + 4
	 && d4 == y + 5 && d5 == y + 6 && d6 == y + 7 && d7 == y + 8
	 && d8 == y + 9 && d9 == y + 10);
}

int
main (void)
{
  test_same_char ();
  test_same_int ();
  test_same_long ();
  test_same_long_long ();
  test_same_pointer ();
  test_same_float ();
  test_same_double ();
  test_same_vector ();
  test_same_small ();
  test_same_floats ();
  test_same_doubles ();
  test_same_large ();
#ifdef __SIZEOF_INT128__
  test_same_int128 ();
#endif
  test_padded ();
  test_many ();
  test_variadic ();
  test_nested (5);
  test_saved (3, 0.5);
  return 0;
}
