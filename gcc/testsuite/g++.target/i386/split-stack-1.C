// An exception that leaves stack segments must also remove the return
// addresses of __morestack from the shadow stack.
// { dg-do run }
// { dg-require-effective-target split_stack }
// { dg-require-effective-target cet }
// { dg-options "-O2 -fsplit-stack -fcf-protection" }
// { dg-skip-if "rejects functions with ENDBR" { *-*-* } { "-fuse-ld=gold" } { "" } }
// { dg-set-target-env-var GLIBC_TUNABLES "glibc.cpu.hwcaps=SHSTK" }

extern "C" void abort (void);

static int destroyed;

struct counter
{
  ~counter () { ++destroyed; }
};

// Use a noinline function to ensure that the buffer is not removed from
// the stack.
static void __attribute__ ((noipa))
use_buffer (char *buf)
{
  buf[0] = '\0';
}

// Every call needs a new stack segment.

static void __attribute__ ((noipa))
down (int i)
{
  char buf[100000];
  counter c;

  use_buffer (buf);
  if (i == 0)
    throw 1;
  down (i - 1);
  use_buffer (buf);
}

static void __attribute__ ((noipa))
rethrow (void)
{
  char buf[100000];

  use_buffer (buf);
  try
    {
      down (4);
    }
  catch (int)
    {
      throw;
    }
}

int
main (void)
{
  int caught = 0;

  for (int i = 0; i < 3; ++i)
    try
      {
	rethrow ();
      }
    catch (int)
      {
	++caught;
      }
  if (caught != 3 || destroyed != 15)
    abort ();
  return 0;
}
