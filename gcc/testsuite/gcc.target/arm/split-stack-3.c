/* Functions in ARM and Thumb mode with both procedure call standards switch to
   a new stack segment.  The linker has to change the mode of a call of
   __morestack, and one that is far away needs a veneer, which can change
   ip.  */
/* { dg-do run { target arm_thumb2_ok } } */
/* { dg-require-effective-target arm_arm_ok } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -Wl,--wrap=__morestack" } */
/* { dg-additional-options "-Wno-psabi -Wl,--section-start=.far=0x8000000" } */

#include <stdarg.h>
#include <stdlib.h>

/* A veneer that changes ip.  */
asm (
"	.pushsection .text\n"
"	.p2align 2\n"
"	.global	__wrap___morestack\n"
"	.type	__wrap___morestack, %function\n"
#ifdef __thumb__
"	.thumb_func\n"
#endif
"__wrap___morestack:\n"
"	mov	ip, #0\n"
"	b	__real___morestack\n"
"	.popsection\n");

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

#define CHECK(COND) do { if (!(COND)) abort (); } while (0)

/* These structures can be in all VFP registers for arguments.  */
struct doubles { double a, b, c, d; };
typedef int vector __attribute__ ((vector_size (16)));
struct vectors { vector a, b, c, d; };

#define TESTS(NAME, ATTR)						\
									\
/* The last arguments are on the stack with both standards.  */	\
									\
static struct doubles ATTR						\
NAME##_doubles (int i, double a, struct doubles s, float f, double g,	\
		double h, double j)					\
{									\
  char buf[2000000];							\
									\
  use_buffer (buf);							\
  CHECK (i == 1 && a == 1.5 && f == 2.5f && g == 3.5 && h == 4.5	\
	 && j == 5.5);							\
  CHECK (s.a == 6.5 && s.b == 7.5 && s.c == 8.5 && s.d == 9.5);		\
  return (struct doubles) { s.d, s.c, s.b, s.a };			\
}									\
									\
static struct vectors ATTR						\
NAME##_vectors (struct vectors s)					\
{									\
  char buf[2000000];							\
									\
  use_buffer (buf);							\
  for (int i = 0; i < 4; ++i)						\
    CHECK (s.a[i] == i && s.b[i] == 10 + i && s.c[i] == 20 + i		\
	   && s.d[i] == 30 + i);					\
  return (struct vectors) { s.d, s.c, s.b, s.a };			\
}									\
									\
static double ATTR __attribute__ ((pcs ("aapcs")))			\
NAME##_base (int i, double a, double b, float f)			\
{									\
  char buf[2000000];							\
									\
  use_buffer (buf);							\
  CHECK (i == 1 && a == 1.5 && b == 2.5 && f == 3.5f);			\
  return a + b;								\
}									\
									\
static int ATTR								\
NAME##_variadic (int a, int b, int n, ...)				\
{									\
  char buf[2000000];							\
  va_list ap;								\
  int res = 0;								\
									\
  use_buffer (buf);							\
  va_start (ap, n);							\
  for (int i = 0; i < n; ++i)						\
    res = 10 * res + va_arg (ap, int);					\
  CHECK (va_arg (ap, double) == a + b + 0.5);				\
  va_end (ap);								\
  return res;								\
}									\
									\
static void __attribute__ ((noipa))					\
NAME (void)								\
{									\
  struct doubles d = { 6.5, 7.5, 8.5, 9.5 };				\
  struct vectors v = { { 0, 1, 2, 3 }, { 10, 11, 12, 13 },		\
		       { 20, 21, 22, 23 }, { 30, 31, 32, 33 } };	\
									\
  d = NAME##_doubles (1, 1.5, d, 2.5f, 3.5, 4.5, 5.5);			\
  CHECK (d.a == 9.5 && d.b == 8.5 && d.c == 7.5 && d.d == 6.5);		\
  v = NAME##_vectors (v);						\
  for (int i = 0; i < 4; ++i)						\
    CHECK (v.a[i] == 30 + i && v.b[i] == 20 + i && v.c[i] == 10 + i	\
	   && v.d[i] == i);						\
  CHECK (NAME##_base (1, 1.5, 2.5, 3.5f) == 4.0);			\
  CHECK (NAME##_variadic (7, 8, 5, 1, 2, 3, 4, 5, 15.5) == 12345);	\
}

TESTS (arm, __attribute__ ((noipa, target ("arm"))))
TESTS (thumb, __attribute__ ((noipa, target ("thumb"))))
TESTS (arm_far, __attribute__ ((noipa, target ("arm"), section (".far"))))
TESTS (thumb_far, __attribute__ ((noipa, target ("thumb"), section (".far"))))

/* A nested function gets the static chain in ip.  */

#define NESTED(NAME, ATTR)						\
									\
static int ATTR								\
NAME##_nested (int x)							\
{									\
  int y = x + 1;							\
									\
  int ATTR								\
  inner (int a, int b, int c, int d, int e)				\
  {									\
    char buf[2000000];							\
									\
    use_buffer (buf);							\
    return x * y + a + b + c + d + e;					\
  }									\
									\
  return inner (1, 2, 3, 4, 5);						\
}

NESTED (arm, __attribute__ ((noipa, target ("arm"))))
NESTED (thumb, __attribute__ ((noipa, target ("thumb"))))

int
main (void)
{
  /* The first call allocates a segment, the second one uses it again.  */
  for (int i = 0; i < 2; ++i)
    {
      arm ();
      thumb ();
      arm_far ();
      thumb_far ();
      CHECK (arm_nested (10) == 125);
      CHECK (thumb_nested (10) == 125);
    }
  return 0;
}
