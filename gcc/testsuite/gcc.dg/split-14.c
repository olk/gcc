/* A new stack segment must not be smaller than requested.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */
/* The stubs of gold for calls from PC-relative code overlap.  */
/* { dg-additional-options "-fuse-ld=bfd" { target { powerpc64le-*-* && has_arch_pwr10 } } } */

#include <stdlib.h>
#include <string.h>

/* These functions are defined in libgcc.  */
extern void *__generic_morestack (size_t *, void *, size_t);
extern void *__generic_releasestack (size_t *);
extern void *__splitstack_makecontext (size_t, void *[10], size_t *);
extern void __splitstack_releasecontext (void *[10]);

/* Test the segment that __morestack gets for a function with arguments on
   the stack.  */

static void
test_morestack (size_t requested)
{
  char arg[sizeof (void *)] = { 1 };
  size_t size = requested;
  size_t available;
  char *sp = __generic_morestack (&size, arg, sizeof arg);

  if (size < requested || sp[0] != 1)
    abort ();
  /* The function can use everything down to this address.  If this
     overwrites the header of the segment, the next call crashes.  */
  memset (sp - size, -1, 64);
  __generic_releasestack (&available);
}

/* This does not test anything if there is no memory for the segment.  */

static void
test_makecontext (size_t requested)
{
  void *context[10];
  size_t size;

  if (__splitstack_makecontext (requested, context, &size) == NULL)
    return;
  if (size < requested)
    abort ();
  __splitstack_releasecontext (context);
}

int
main (void)
{
  size_t size;

  /* The smallest segment has the size of a page or of a signal stack.  */
  for (size = 64; size < 200000; size += sizeof (void *))
    {
      test_morestack (size);
      test_makecontext (size);
    }
  /* This size does not fit into an unsigned int.  */
  test_makecontext ((size_t) 5 << 30);
  return 0;
}
