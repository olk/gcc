/* Without CFI directives, the assembler creates unwind information from the
   directives .frame, .mask and .prologue.  It must be right for the function
   behind the stack check.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack -fno-exceptions -fno-asynchronous-unwind-tables -fno-unwind-tables -g0" } */

#include <stdlib.h>
#include <unwind.h>

static int seen_f, seen_g, seen_main, frames;

int main (void);

/* Use a noipa function to ensure that the buffer is not removed from the
   stack.  */

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

static int __attribute__ ((noipa)) f (int);
static int __attribute__ ((noipa)) g (int);

static _Unwind_Reason_Code
trace (struct _Unwind_Context *context, void *arg __attribute__ ((unused)))
{
  void *start = _Unwind_FindEnclosingFunction ((void *)
					       _Unwind_GetIP (context));

  seen_f += start == (void *) f;
  seen_g += start == (void *) g;
  seen_main += start == (void *) main;
  return ++frames == 100 ? _URC_NORMAL_STOP : _URC_NO_REASON;
}

static int __attribute__ ((noipa))
f (int i)
{
  char buf[300];

  use_buffer (buf);
  _Unwind_Backtrace (trace, NULL);
  use_buffer (buf);
  return i;
}

/* The buffer needs a new stack segment.  */

static int __attribute__ ((noipa))
g (int i)
{
  char buf[2000000];

  use_buffer (buf);
  i = f (i);
  use_buffer (buf);
  return i;
}

int
main (void)
{
  if (g (3) != 3 || seen_f != 1 || seen_g != 1 || seen_main != 1)
    abort ();
  return 0;
}
