/* While __morestack goes back to the old stack, a signal handler must find the
   value of %ebx that the caller of the function has.  */
/* { dg-do run { target { ia32 && *-*-linux* } } } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -fsplit-stack -fasynchronous-unwind-tables" } */

#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unwind.h>

#define VALUE 0x12345

static volatile sig_atomic_t found, wrong;

static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

void __attribute__ ((noipa, used))
new_segment (void)
{
  char buf[2000000];

  use_buffer (buf);
}

/* Call new_segment with a known value in %ebx.  */

static void __attribute__ ((noipa))
caller (void)
{
  int value = VALUE;

  asm volatile ("call new_segment" : "+b" (value)
		: : "eax", "ecx", "edx", "cc", "memory");
}

static _Unwind_Reason_Code
trace (struct _Unwind_Context *context, void *arg __attribute__ ((unused)))
{
  int interrupted;

  if (_Unwind_GetRegionStart (context) != (uintptr_t) caller)
    return _URC_NO_REASON;

  /* If the signal has interrupted this function itself, %ebx can have another
     value.  */
  _Unwind_GetIPInfo (context, &interrupted);
  if (interrupted)
    return _URC_END_OF_STACK;

  ++found;
  if (_Unwind_GetGR (context, 3) != VALUE)
    ++wrong;
  return _URC_END_OF_STACK;
}

static void
handler (int sig __attribute__ ((unused)))
{
  _Unwind_Backtrace (trace, NULL);
}

int
main (void)
{
  struct itimerval timer = { { 0, 100 }, { 0, 100 } };

  signal (SIGALRM, handler);
  setitimer (ITIMER_REAL, &timer, NULL);
  while (found < 2000)
    caller ();
  signal (SIGALRM, SIG_IGN);

  if (wrong)
    abort ();
  return 0;
}
