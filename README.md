This is a fork of the GNU Compiler Collection (GCC).  It implements
the class fiber_context from the C++ proposal P0876:

  https://github.com/olk/P0876/

A fiber is a function that runs on a stack of its own.  It can be
suspended at any point, together with the functions that it has
called, and it continues there when it is resumed.  A fiber_context
represents a suspended fiber: resume() suspends the running fiber and
continues the one that the object represents.  There is no scheduler:
a fiber runs until it resumes another one.

The class is std::experimental::fiber_context in the header
<experimental/fiber_context>.  It needs C++20 or later:

  g++ -std=c++20 prog.cc -lstdc++exp

Stacks of fibers:

- By default, the library allocates a stack for each fiber: 128 KiB
  on most 64-bit targets, 64 KiB on 32-bit targets.  The option
  -ffiber-stack-size= sets another size.  The stack only takes memory
  that the fiber uses, and an inaccessible page below it ends the
  program if the stack overflows.

- The program can provide the stack as a `std::span<std::byte>`, with a
  function that releases it after the fiber has ended.

- With -fsplit-stack, the stacks from the library grow when they are
  too small, but those from the program do not.  This is available on
  GNU/Linux for x86, 64-bit PowerPC and S/390.

- As an extension, std::experimental::unwind() ends a suspended fiber
  early and destroys the objects on its stack.

For details, see "Fibers" in the libstdc++ manual, in the file
libstdc++-v3/doc/xml/manual/using.xml.

Performance:

The benchmark fibonacci.cc computes fib(n) recursively on a fiber that
serves as a generator: for each leaf of the recursion, the fiber
switches to its caller with the value, and the caller switches back.
The table compares this with a plain recursion that passes each value
to a callback function:

|  n |  values | recursion [ns/value] | generator [ns/value] | relative |
|---:|--------:|---------------------:|---------------------:|---------:|
|  2 |       2 |                 3.85 |                17.36 |     4.51 |
|  3 |       3 |                 3.35 |                14.88 |     4.44 |
|  4 |       5 |                 3.77 |                12.70 |     3.37 |
|  5 |       8 |                 3.14 |                11.45 |     3.65 |
| 10 |      89 |                 3.10 |                 9.65 |     3.11 |
| 15 |     987 |                 3.20 |                 9.56 |     2.99 |
| 20 |   10946 |                 3.18 |                 9.61 |     3.02 |
| 25 |  121393 |                 3.38 |                 9.59 |     2.84 |
| 30 | 1346269 |                 3.23 |                 9.57 |     2.96 |

From n = 8 on, a value takes about 10 ns, including both switches.
For a small n, a fiber yields only a few values, so creating the fiber
makes up more of the time.  All fibers use one stack that the program
provides, so the times do not include the allocation of a stack.

The program ran on one core of an Intel Xeon E5-2620 v4 (x86-64, up to
3.0 GHz) under Linux 7.2.9, compiled with -O2 by the g++ from this
repository (GCC 17.0.0).  Each time is the shortest of 40 runs with
about 4 million values each.  The source is in the directory
libstdc++-v3/testsuite/performance/experimental/fiber_context, and the
program prints all n from 2 to 30.

Bugs of GCC that this fork fixes:

These bugs are in released versions of GCC and in trunk (r17-6836).
They are described here, because the creation of accounts for GCC's
Bugzilla is restricted.  The first one is in the compiler.  The other
two are in the part of libgcc that supports -fsplit-stack.

- Wrong code for exception handlers, fixed by commit [9bea08544bc]

  With -O2 and -Os, g++ can compile a function with several handlers so
  that an exception terminates the program, although the caller would
  catch it.  This happens if the destructor of an exception throws at
  the end of a handler `catch (...)`, and another handler of the
  function ends with the same code.

  Each handler ends with a call of `__cxa_end_catch`.  g++ marks this
  call as nothrow if the destructor of the handler's type cannot throw,
  but it does not know the type in `catch (...)`.  The tail-merge pass
  merges both calls without comparing this (`merge_stmts_p` in
  gcc/tree-ssa-tail-merge.cc).  If the nothrow call remains, it has no
  entry in the table for the unwinder, and the exception terminates the
  program.  This could also happen when unwind() ended a fiber.

  All tested versions since GCC 4.7 have this bug (4.7.4 to 16.2 and
  trunk).  The option -fno-tree-tail-merge avoids it.

  <details>
  <summary>Test program</summary>

  ```c++
  // catch.C
  struct S
  {
    ~S () noexcept (false) { throw 1; }
  };

  __attribute__((noipa)) void
  f (int i)
  {
    if (i == 0)
      throw S ();
  }

  __attribute__((noipa)) void
  g ()
  {
    try { f (0); }
    catch (long) { f (1); }
    catch (...) { f (2); }
    f (3);
  }

  int
  main ()
  {
    try { g (); }
    catch (int) { return 0; }
    __builtin_abort ();
  }
  ```

  ```
  $ g++ -std=c++11 -O2 catch.C
  $ ./a.out
  terminate called after throwing an instance of 'int'
  Aborted (core dumped)
  ```

  </details>

- Crash on i386, fixed by commit [6f1cda6cab5]

  A 32-bit program can crash if a function in a shared library needs
  more stack and the current stack segment is almost used up.  The
  function `__morestack` then allocates a new segment, while it runs on
  the rest of the old one.  libgcc reserves 1024 bytes for this (BACKOFF
  in libgcc/config/i386/morestack.S), which is not enough with a new
  glibc.

  In a shared library, `__morestack` calls `___tls_get_addr` for its
  thread-local variables.  Since glibc 2.42, this function saves the
  vector registers on the stack ([glibc bug 32996]).  On a CPU with AVX,
  they take 832 bytes, and `__morestack` needs a reserve of at least
  1340 bytes in total.  The fix enlarges it to 2560 bytes.  A later
  commit ([d22552cdc4b]) enlarges it to 3584 bytes, because an exception
  thrown close to the end of a segment can need 3000 bytes.

  All tested versions crash with glibc 2.44 (GCC 13.5 to 16.2 and trunk)
  and with the glibc 2.41 of Debian 13, which contains the same change
  (GCC 12.4 to 14.2).  With glibc 2.35 and 2.36, the test passes.  Go
  programs are affected, too: go.test/test/stack.go from the testsuite
  of GCC crashes with -m32 in almost every run.

  <details>
  <summary>Test program</summary>

  ```c
  /* t.c */
  #ifdef LIB

  __attribute__((noipa)) void
  g (void)
  {
    char buf[2000];
    asm volatile ("" : : "r" (buf) : "memory");
  }

  #else

  void g (void);
  void (*volatile p) (void) = g;

  /* Use up the current stack segment, then call p.  */
  __attribute__((noipa)) void
  f (void)
  {
    char buf[200];
    char *guard;
    asm volatile ("movl %%gs:0x30, %0" : "=r" (guard) : "r" (buf) : "memory");
    if (buf < guard)
      p ();
    else
      f ();
    asm volatile ("" : : "r" (buf) : "memory");
  }

  /* Leave the initial stack, which is larger than libgcc knows.  */
  __attribute__((noipa)) void
  h (void)
  {
    char buf[32000];
    asm volatile ("" : : "r" (buf) : "memory");
    f ();
    asm volatile ("" : : "r" (buf) : "memory");
  }

  int
  main (void)
  {
    h ();
  }

  #endif
  ```

  ```
  $ gcc -m32 -O2 -fsplit-stack -fPIC -shared -DLIB t.c -o libt.so
  $ gcc -m32 -O2 -fsplit-stack t.c ./libt.so -o t
  $ ./t
  Segmentation fault (core dumped)
  ```

  </details>

- Leaked guard pages, fixed by commit [ee93b47c4b1]

  If the environment variable SPLIT_STACK_GUARD is set, libgcc adds an
  inaccessible guard page to each stack segment.  When it releases the
  segment, `__morestack_release_segments` in libgcc/generic-morestack.c
  does not unmap this page.  This also happens when a thread ends.  A
  program that releases many segments cannot allocate more stack at some
  point, and it ends with the message "unable to allocate additional
  stack space: errno 12".

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  The
  code has been like this since -fsplit-stack was added in GCC 4.6.

  <details>
  <summary>Test program</summary>

  ```c
  /* guard.c */
  #include <stdio.h>

  void *__splitstack_makecontext (size_t, void *[10], size_t *);
  void __splitstack_releasecontext (void *[10]);

  static int
  mappings (void)
  {
    int c, n = 0;
    FILE *f = fopen ("/proc/self/maps", "r");
    while ((c = getc (f)) != EOF)
      n += c == '\n';
    fclose (f);
    return n;
  }

  int
  main (void)
  {
    void *context[10];
    size_t size;
    int before = mappings ();
    for (int i = 0; i < 1000; i++)
      {
        __splitstack_makecontext (65536, context, &size);
        __splitstack_releasecontext (context);
      }
    int after = mappings ();
    printf ("%d mappings before, %d after\n", before, after);
    return after - before >= 1000;
  }
  ```

  ```
  $ gcc -O2 guard.c
  $ ./a.out
  31 mappings before, 31 after
  $ SPLIT_STACK_GUARD=1 ./a.out
  31 mappings before, 1031 after
  ```

  </details>

[9bea08544bc]: https://github.com/olk/gcc/commit/9bea08544bc7029e8505c1a34b05c59302f1eb5a
[6f1cda6cab5]: https://github.com/olk/gcc/commit/6f1cda6cab50bde5c7df21a8c473d0c41e546c93
[d22552cdc4b]: https://github.com/olk/gcc/commit/d22552cdc4b308b45871d1399b519f07d830387b
[ee93b47c4b1]: https://github.com/olk/gcc/commit/ee93b47c4b139427711bf9a09985c96eb56e24d5
[glibc bug 32996]: https://sourceware.org/bugzilla/show_bug.cgi?id=32996

----------------------------------------------------------------------

This directory contains the GNU Compiler Collection (GCC).

The GNU Compiler Collection is free software.  See the files whose
names start with COPYING for copying permission.  The manuals, and
some of the runtime libraries, are under different terms; see the
individual source files for details.

The directory INSTALL contains copies of the installation information
as HTML and plain text.  The source of this information is
gcc/doc/install.texi.  The installation information includes details
of what is included in the GCC sources and what files GCC installs.

See the file gcc/doc/gcc.texi (together with other files that it
includes) for usage and porting information.  An online readable
version of the manual is in the files gcc/doc/gcc.info*.

See http://gcc.gnu.org/bugs/ for how to report bugs usefully.

Copyright years on GCC source files may be listed using range
notation, e.g., 1987-2012, indicating that every year in the range,
inclusive, is a copyrightable year that could otherwise be listed
individually.
