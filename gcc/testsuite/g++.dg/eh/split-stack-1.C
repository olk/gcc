// An exception that leaves a stack segment must find the segment of the
// caller again, even if the caller is a small function at the very top
// of it.
// { dg-do run }
// { dg-require-effective-target split_stack }
// { dg-options "-O2 -fsplit-stack" }

extern "C" void abort (void);

// libgcc uses this variable to keep track of the stack segments.
extern "C" __thread void *__morestack_current_segment;

// Use a noinline function to ensure that the buffer is not removed from
// the stack.
static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

// This needs a stack segment of its own.

static void __attribute__ ((noipa))
large (void)
{
  char buf[100000];

  use_buffer (buf);
  throw 1;
}

static void __attribute__ ((noipa))
small (void)
{
  void *segment = __morestack_current_segment;

  try
    {
      large ();
    }
  catch (int)
    {
    }
  if (__morestack_current_segment != segment)
    abort ();
}

static void __attribute__ ((noipa))
down (int i)
{
  if (i > 0)
    down (i - 1);
  else
    small ();
  __asm__ volatile ("");
}

// The buffer does not fit on the initial stack, so the loop runs in a
// stack segment.  In one of the iterations there is enough space for
// down but not for small, which then runs at the top of a new segment.
// Start with the deepest recursion: otherwise this segment would be large
// enough for the function large, too.

static void __attribute__ ((noipa))
run (void)
{
  char buf[20000];
  int i;

  use_buffer (buf);
  for (i = 3000; i >= 0; --i)
    down (i);
  use_buffer (buf);
}

int
main (void)
{
  run ();
  return 0;
}
