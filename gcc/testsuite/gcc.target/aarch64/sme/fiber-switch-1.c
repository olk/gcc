/* { dg-do run { target { aarch64_sme_hw && fiber_switch } } } */
/* { dg-options "-O2" } */
/* { dg-skip-if "the lazy save of ZA does not work, not even without fibers" { aarch64_big_endian } } */

/* Fibers that switch while ZA holds data of theirs.  The thread has only one
   ZA and one TPIDR2_EL0, which describes where to save it.  */

#pragma GCC target "+sme"

#include <arm_sme.h>

typedef void *fiber_state[6];

char stacks[2][65536] __attribute__ ((aligned (16)));
int errors;

static void __attribute__ ((noinline))
fill (int id) __arm_streaming __arm_inout ("za")
{
  for (unsigned int i = 0; i < svcntsb (); ++i)
    svwrite_hor_za8_m (0, i, svptrue_b8 (), svdup_s8 (id * 32 + i));
}

static int __attribute__ ((noinline))
check (int id) __arm_streaming __arm_in ("za")
{
  int bad = 0;
  for (unsigned int i = 0; i < svcntsb (); ++i)
    {
      svint8_t row = svread_hor_za8_m (svdup_s8 (0), svptrue_b8 (), 0, i);
      svbool_t ne = svcmpne_n_s8 (svptrue_b8 (), row, id * 32 + i);
      bad += svptest_any (svptrue_b8 (), ne);
    }
  return bad;
}

/* Switch to the fiber with the state NEXT, N times, while ZA is live.  Return
   the state of the fiber that has resumed this one.  */

__arm_new ("za") static void * __attribute__ ((noinline))
work (int id, void *next, int n)
{
  fill (id);
  while (n--)
    {
      fiber_state self;
      next = __builtin_fiber_switch (self, next, self);
      errors += check (id);
    }
  return next;
}

/* The caller of the function that switches has live data in ZA.  */

static void * __attribute__ ((noinline))
switch_outside (void *next)
{
  fiber_state self;
  return __builtin_fiber_switch (self, next, self);
}

__arm_new ("za") static void * __attribute__ ((noinline))
work_outside (int id, void *next, int n)
{
  fill (id);
  while (n--)
    {
      next = switch_outside (next);
      errors += check (id);
    }
  return next;
}

static void
entry1 (void *state, void *next)
{
  __builtin_fiber_jump (work (1, next, 10), 0);
}

static void
entry2 (void *state, void *next)
{
  __builtin_fiber_jump (work_outside (2, next, 10), 0);
}

__arm_new ("za") static void __attribute__ ((noinline))
loop (void **states)
{
  fill (3);
  for (int i = 0; i < 11; ++i)
    for (int j = 0; j < 2; ++j)
      {
	fiber_state self;
	states[j] = __builtin_fiber_switch (self, states[j], self);
	errors += check (3);
      }
}

int
main ()
{
  fiber_state s1, s2;
  __builtin_fiber_init (s1, stacks[1], entry1);
  __builtin_fiber_init (s2, stacks[2], entry2);
  void *states[2] = { s1, s2 };
  loop (states);
  if (states[0] || states[1] || errors)
    __builtin_abort ();
  return 0;
}
