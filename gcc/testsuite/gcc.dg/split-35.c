/* The resolver of an ifunc symbol must not check the stack, because a static
   program can call it before the thread pointer is set.  This file only has
   resolvers and functions that are inlined into them.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-ifunc "" } */
/* { dg-options "-O2 -fsplit-stack" } */

typedef int func (int);
extern func impl1, impl2;
extern int flag, size, data[64];

static inline void __attribute__ ((always_inline))
use_buffer (char *buf)
{
  __asm__ volatile ("" : : "r" (buf) : "memory");
}

/* The attribute is on a declaration that follows the resolver.  */

static func *
resolver1 (void)
{
  char buf[100000];

  use_buffer (buf);
  return impl1;
}

func ifunc1 __attribute__ ((ifunc ("resolver1")));

/* The declaration is first.  The allocation has a check of its own.  */

func ifunc2 __attribute__ ((ifunc ("resolver2")));

func *
resolver2 (void)
{
  use_buffer (__builtin_alloca (size));
  return impl1;
}

/* The buffers belong to a function that is inlined.  */

static inline int __attribute__ ((always_inline))
inlined (int n)
{
  char buf1[100000], buf2[n];

  use_buffer (buf1);
  use_buffer (buf2);
  return buf1[0] + buf2[0];
}

static func *
resolver3 (void)
{
  return inlined (size) ? impl1 : impl2;
}

func ifunc3 __attribute__ ((ifunc ("resolver3")));

/* The attribute names an alias of an alias of the resolver.  */

func ifunc4 __attribute__ ((ifunc ("resolver4c")));
func *resolver4c (void) __attribute__ ((alias ("resolver4b")));
func *resolver4b (void) __attribute__ ((alias ("resolver4a")));

func *
resolver4a (void)
{
  char buf[100000];

  use_buffer (buf);
  return impl1;
}

/* The same in the opposite order.  */

func *
resolver5a (void)
{
  char buf[100000];

  use_buffer (buf);
  return impl2;
}

func *resolver5b (void) __attribute__ ((alias ("resolver5a")));
func *resolver5c (void) __attribute__ ((alias ("resolver5b")));
func ifunc5 __attribute__ ((ifunc ("resolver5c")));

/* The compiler moves the end of this function to another function, because it
   inlines the beginning into the next two.  */

static func *
resolver6 (void)
{
  if (__builtin_expect (flag != 0, 1))
    return impl1;
  for (int i = 0; i < 64; ++i)
    {
      char buf[size];

      use_buffer (buf);
      data[i] += i;
    }
  for (int i = 0; i < 64; ++i)
    {
      data[i] *= 3;
      use_buffer ((char *) data);
    }
  return impl2;
}

func ifunc6 __attribute__ ((ifunc ("resolver6")));

static func *
resolver7 (void)
{
  return resolver6 ();
}

func ifunc7 __attribute__ ((ifunc ("resolver7")));

static func *
resolver8 (void)
{
  return resolver6 () == impl1 ? impl2 : impl1;
}

func ifunc8 __attribute__ ((ifunc ("resolver8")));

/* { dg-final { scan-assembler-not "__morestack" } } */
