// { dg-do run { target c++11 } }
// { dg-require-effective-target mmap }
// { dg-require-effective-target sysconf }
// { dg-additional-options "-ffiber-protect-unwind" }

// A foreign exception has no header in front of it that could be read.

#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <unwind.h>

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

#ifdef __USING_SJLJ_EXCEPTIONS__
#define _Unwind_RaiseException _Unwind_SjLj_RaiseException
#endif

int deleted;

void
cleanup (_Unwind_Reason_Code, _Unwind_Exception *)
{
  ++deleted;
}

__attribute__((noipa)) void
raise_foreign (_Unwind_Exception *exc)
{
  _Unwind_RaiseException (exc);
  abort ();
}

// Another exception leaves the handler.
__attribute__((noipa)) void
replace (_Unwind_Exception *exc)
{
  try { raise_foreign (exc); }
  catch (...) { throw 1; }
}

int
main ()
{
  // The page in front of the exception is not readable.
  long size = sysconf (_SC_PAGESIZE);
  void *p = mmap (0, 2 * size, PROT_READ | PROT_WRITE,
		  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED || mprotect (p, size, PROT_NONE) != 0)
    abort ();
  _Unwind_Exception *exc = (_Unwind_Exception *) ((char *) p + size);
  exc->exception_cleanup = cleanup;

  try { replace (exc); }
  catch (int)
    {
      if (deleted != 1)
	abort ();
      return 0;
    }
  abort ();
}
