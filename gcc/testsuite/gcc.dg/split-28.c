/* When unwinding leaves a stack segment, __morestack has to continue it on the
   old stack.  The stop function needs a stack segment, too, and gets the one
   that was just left.  */
/* { dg-do run } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fexceptions -fsplit-stack" } */

#include <stdlib.h>
#include <string.h>
#include <unwind.h>

static struct _Unwind_Exception exception;
static int calls;

/* Use a noinline function to ensure that the buffer is not removed from
   the stack.  */
static void __attribute__ ((noipa))
use_buffer (char *buf, size_t size)
{
  memset (buf, 0x55, size);
}

static _Unwind_Reason_Code
stop (int version __attribute__ ((unused)), _Unwind_Action actions,
      _Unwind_Exception_Class cls __attribute__ ((unused)),
      struct _Unwind_Exception *exc __attribute__ ((unused)),
      struct _Unwind_Context *context __attribute__ ((unused)),
      void *arg __attribute__ ((unused)))
{
  char buf[2000];

  use_buffer (buf, sizeof (buf));
  ++calls;
  if (actions & _UA_END_OF_STACK)
    exit (calls > 100 ? 0 : 1);
  return _URC_NO_REASON;
}

/* This needs several stack segments.  */

static void __attribute__ ((noipa))
down (int i)
{
  char buf[3000];

  use_buffer (buf, sizeof (buf));
  if (i > 0)
    down (i - 1);
  else
    _Unwind_ForcedUnwind (&exception, stop, NULL);
  use_buffer (buf, sizeof (buf));
}

int
main (void)
{
  down (100);
  abort ();
}
