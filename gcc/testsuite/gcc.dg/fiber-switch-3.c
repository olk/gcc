/* { dg-do run } */
/* { dg-options "-O2 -fshrink-wrap -fshrink-wrap-separate" } */
/* { dg-require-effective-target fiber_switch } */

/* The registers that a function expects a call to preserve are saved on every
   path that leads to a switch, although the function saves some registers on
   other paths only.  */

#ifdef __i386__
# define ENTRY __attribute__ ((fastcall))
#else
# define ENTRY
#endif

typedef void *fiber_state[6];

fiber_state main_state, other_state;
char stack[65536] __attribute__ ((aligned (16)));
void *next;

int __attribute__ ((noipa))
identity (int i)
{
  return i;
}

/* Use many registers.  */

ENTRY void
trash (void *state, void *value)
{
  int a[24];
  double d[24];
  for (int n = 0;; ++n)
    {
      for (int i = 0; i < 24; ++i)
	{
	  a[i] = identity (n + i);
	  d[i] = identity (n - i);
	}
      for (int k = 0; k < 4; ++k)
	for (int i = 0; i < 24; ++i)
	  {
	    a[i] += a[(i + 1) % 24] * a[(i + 5) % 24];
	    d[i] += d[(i + 1) % 24] * d[(i + 5) % 24];
	  }
      asm volatile ("" : : "r" (a), "r" (d) : "memory");
      value = __builtin_fiber_switch (state, next, state);
    }
}

/* The switch is in a block of its own.  */

int __attribute__ ((noipa))
work (int i, int *p)
{
  if (i == 0)
    return *p;
  if (i & 1)
    {
      next = main_state;
      __builtin_fiber_switch (main_state, other_state, main_state);
      return i;
    }
  int sum = 0;
  for (int k = 0; k < i; ++k)
    sum += identity (p[k & 3]) * identity (k);
  return sum;
}

int __attribute__ ((noipa))
test (int a, int b, int c, int d, int e, int f, double x, double y, double z)
{
  int p[4] = { 1, 2, 3, 4 };
  int s = 0;
  for (int i = 0; i < 100; ++i)
    {
      s += work (i, p) & 7;
      if (identity (a) != 1 || identity (b) != 2 || identity (c) != 3
	  || identity (d) != 4 || identity (e) != 5 || identity (f) != 6)
	__builtin_abort ();
      asm ("" : "+m" (p));
      if (x + i != 1.5 + i || y * 2 != 5 || z - i != 3.5 - i)
	__builtin_abort ();
    }
  return s;
}

int
main ()
{
  __builtin_fiber_init (other_state, stack + sizeof (stack),
			(void (*) (void *, void *)) trash);
  test (1, 2, 3, 4, 5, 6, 1.5, 2.5, 3.5);
  return 0;
}
