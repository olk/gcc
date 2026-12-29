/* The size of a frame with SVE registers is not a constant.  */
/* { dg-do run { target { aarch64_sve_hw } } } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -march=armv8.2-a+sve -fsplit-stack" } */

#include <arm_sve.h>
#include <stdlib.h>

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

/* The callers have to save their vectors on the stack.  */

static int __attribute__ ((noipa))
clobber (int i)
{
  asm volatile ("" : : : "z0", "z1", "z2", "z8", "z9", "z16", "z31", "p0",
		"p4");
  return i + 1;
}

static int __attribute__ ((noipa))
small (int i)
{
  svint32_t x = svindex_s32 (i, 3);

  i = clobber (i);
  return svaddv_s32 (svptrue_b32 (), x) + i;
}

/* The buffer needs a new stack segment.  */

static int __attribute__ ((noipa))
large (int i)
{
  char buf[2000000];
  svint32_t x = svindex_s32 (i, 3);

  use_buffer (buf);
  i = clobber (i);
  return svaddv_s32 (svptrue_b32 (), x) + i;
}

/* Reach the end of several segments.  */

static int __attribute__ ((noipa))
recurse (int i)
{
  char buf[40];
  int res;

  use_buffer (buf);
  res = small (i);
  if (i > 0 && recurse (i - 1) != 0)
    abort ();
  use_buffer (buf);
  return res != small (i);
}

int
main (void)
{
  int expected = 6;

  for (int i = 0; i < (int) svcntw (); ++i)
    expected += 5 + 3 * i;
  if (small (5) != expected || large (5) != expected || recurse (5000) != 0)
    abort ();
  return 0;
}
