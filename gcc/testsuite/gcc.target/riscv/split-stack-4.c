/* The size of a frame with vector registers is not a constant.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target riscv_v_ok } */
/* { dg-options "-O2 -fsplit-stack" } */
/* { dg-add-options riscv_v } */

#include <riscv_vector.h>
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
  asm volatile ("" : : : "v0", "v1", "v2", "v8", "v9", "v16", "v31");
  return i + 1;
}

static inline int __attribute__ ((always_inline))
sum (vint32m2_t x, size_t vl)
{
  vint32m1_t zero = __riscv_vmv_s_x_i32m1 (0, 1);

  return __riscv_vmv_x_s_i32m1_i32 (__riscv_vredsum_vs_i32m2_i32m1 (x, zero,
								    vl));
}

static int __attribute__ ((noipa))
small (int i)
{
  size_t vl = __riscv_vsetvlmax_e32m2 ();
  vint32m2_t x = __riscv_vreinterpret_v_u32m2_i32m2 (__riscv_vid_v_u32m2 (vl));

  x = __riscv_vadd_vx_i32m2 (__riscv_vmul_vx_i32m2 (x, 3, vl), i, vl);
  i = clobber (i);
  return sum (x, vl) + i;
}

/* The buffer needs a new stack segment.  */

static int __attribute__ ((noipa))
large (int i)
{
  char buf[2000000];
  size_t vl = __riscv_vsetvlmax_e32m2 ();
  vint32m2_t x = __riscv_vreinterpret_v_u32m2_i32m2 (__riscv_vid_v_u32m2 (vl));

  x = __riscv_vadd_vx_i32m2 (__riscv_vmul_vx_i32m2 (x, 3, vl), i, vl);
  use_buffer (buf);
  i = clobber (i);
  return sum (x, vl) + i;
}

/* This function uses vectors before it needs its frame.  It has to configure
   them behind the stack check, because system calls change the
   configuration.  */

static int __attribute__ ((noipa))
early (int *a, int *b, int n, int m)
{
  int i = 0;

  do
    {
      vint32m1_t x = __riscv_vle32_v_i32m1 (a + 4 * i, 4);

      x = __riscv_vadd_vx_i32m1 (x, m, 4);
      __riscv_vse32_v_i32m1 (b + 4 * i, x, 4);
    }
  while (++i < n);
  if (__builtin_expect (m == 12345, 0))
    {
      char buf[2000000];

      use_buffer (buf);
      return buf[0];
    }
  return i;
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
  int a[16] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 };
  int b[16] = { 0 };

  for (int i = 0; i < (int) __riscv_vsetvlmax_e32m2 (); ++i)
    expected += 5 + 3 * i;
  if (small (5) != expected || large (5) != expected || recurse (5000) != 0
      || early (a, b, 4, 7) != 4)
    abort ();
  for (int i = 0; i < 16; ++i)
    if (b[i] != a[i] + 7)
      abort ();
  return 0;
}
