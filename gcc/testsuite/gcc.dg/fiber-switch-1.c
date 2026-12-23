/* { dg-do run } */
/* { dg-options "-O2" } */
/* { dg-require-effective-target fiber_switch } */

#ifdef __i386__
# define ENTRY __attribute__ ((fastcall))
#else
# define ENTRY
#endif

typedef void *state[6];

state main_state, fiber_state;
__attribute__ ((aligned (16))) char stack[64 * 1024];
int step;

__attribute__ ((noinline)) void *
resume (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

ENTRY static void
entry (void *self, void *value)
{
  if (self != fiber_state || value != &step)
    __builtin_abort ();
  step = 1;
  /* Values in registers of all kinds that a call preserves or not.  */
  long i = step * 11L;
  double d = step * 1.5;
  value = resume (fiber_state, main_state, (void *) 0);
  if (i != 11 || d != 1.5 || value != fiber_state)
    __builtin_abort ();
  step = 2;
  __builtin_fiber_jump (main_state, main_state);
}

int
main (void)
{
  __builtin_fiber_init (fiber_state, stack + sizeof (stack),
			(void (*) (void *, void *)) entry);
  volatile long vi = 7;
  volatile double vd = 2.5;
  long i = vi;
  double d = vd;
  if (step != 0)
    __builtin_abort ();
  if (resume (main_state, fiber_state, &step) != 0 || step != 1)
    __builtin_abort ();
  if (i != 7 || d != 2.5)
    __builtin_abort ();
  /* The result comes from the fiber that jumped.  */
  if (__builtin_fiber_switch (main_state, fiber_state, fiber_state)
      != main_state
      || step != 2)
    __builtin_abort ();
  if (i != 7 || d != 2.5)
    __builtin_abort ();
  return 0;
}
