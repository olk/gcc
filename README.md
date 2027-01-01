# GCC with `fiber_context`

This is a fork of the GNU Compiler Collection (GCC).  It implements the class `fiber_context` from the C++
proposal [P0876](https://github.com/olk/P0876/) in g++ and libstdc++.

A fiber is a function that runs on a stack of its own. It can be suspended at
any point, together with the functions that it has called, and it continues
there when it is resumed. A `fiber_context` represents a suspended fiber:
`resume()` suspends the running fiber and continues the one that the object
represents. There is no scheduler: a fiber runs until it resumes another one.

The class is `std::experimental::fiber_context` in the header
`<experimental/fiber_context>`. It needs C++20 or later:

```
g++ -std=c++20 prog.cc -lstdc++exp
```

## Stacks of fibers:

- By default, the library allocates a stack for each fiber: 128 KiB
  on most 64-bit targets, 64 KiB on 32-bit targets.  The option
  `-ffiber-stack-size=` sets another size.  The stack only takes memory
  that the fiber uses, and an inaccessible page below it ends the
  program if the stack overflows.

- The program can provide the stack as a `std::span<std::byte>`, with a
  function that releases it after the fiber has ended.

- With `-fsplit-stack`, the stacks from the library grow when they are
  too small, but those from the program do not.  The table below shows
  the platforms that support this.

- As an extension, `std::experimental::unwind()` ends a suspended fiber
  early and destroys the objects on its stack.

For details, see "Fibers" in the libstdc++ manual, in the file
libstdc++-v3/doc/xml/manual/using.xml.

## Supported platforms:

The table shows which platforms support fibers, and where their stacks can
grow with `-fsplit-stack`:

| System          | Processor                     | Target                  | `fiber_context` | `-fsplit-stack` | Tested     |
|:----------------|:------------------------------|:------------------------|:---------------:|:---------------:|:-----------|
| GNU/Linux       | x86-64                        | x86_64-linux-gnu        |       yes       |       yes       | yes        |
| GNU/Linux       | x86-64, x32 ABI               | x86_64-linux-gnux32     |       yes       |       yes       | yes        |
| GNU/Linux       | i386                          | i686-linux-gnu          |       yes       |       yes       | yes        |
| GNU/Linux       | AArch64                       | aarch64-linux-gnu       |       yes       |       yes       | in QEMU    |
| GNU/Linux       | Alpha                         | alpha-linux-gnu         |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 32-bit Arm, ARMv6K or later   | arm-linux-gnueabihf     |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 32-bit Arm, ARMv5T to ARMv6   | arm-linux-gnueabi       |       yes       |       no        | in QEMU    |
| GNU/Linux       | 64-bit LoongArch              | loongarch64-linux-gnu   |       yes       |       yes       | in QEMU    |
| GNU/Linux       | MIPS, o32 ABI                 | mipsel-linux-gnu        |       yes       |       yes       | in QEMU    |
| GNU/Linux       | MIPS, n64 ABI                 | mips64el-linux-gnuabi64 |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 32-bit PowerPC                | powerpc-linux-gnu       |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 64-bit PowerPC, big endian    | powerpc64-linux-gnu     |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 64-bit PowerPC, little endian | powerpc64le-linux-gnu   |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 32-bit RISC-V                 | riscv32-linux-gnu       |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 64-bit RISC-V                 | riscv64-linux-gnu       |       yes       |       yes       | in QEMU    |
| GNU/Linux       | S/390, 64-bit                 | s390x-linux-gnu         |       yes       |       yes       | in QEMU    |
| GNU/Linux       | 64-bit SPARC                  | sparc64-linux-gnu       |       yes       |       yes       | in QEMU    |
| Linux with musl | x86-64                        | x86_64-linux-musl       |       yes       |       no        | yes        |
| macOS           | x86-64                        | x86_64-apple-darwin     |       yes       |       no        | in Darling |
| macOS           | AArch64                       | aarch64-apple-darwin    |       no        |       no        |            |
| AIX             | PowerPC, 64-bit programs      | powerpc-ibm-aix7.2      |       yes       |       no        | partly     |
| AIX             | PowerPC, 32-bit programs      | powerpc-ibm-aix7.2      |       no        |       no        |            |
| Windows         | all                           | x86_64-w64-mingw32      |       no        |       no        |            |

GNU/Linux means Linux with glibc.  Tested means that the tests for fibers
and split stacks in the testsuite of GCC pass.  They ran in the emulator
QEMU for other processors than x86, and with Darling on Linux for macOS.
For AIX, only the tests in C and the unwinder ran, also in QEMU.  GCC
itself does not support macOS on AArch64 yet.

`-fsplit-stack` needs glibc, because the limit of the stack is in a field
of glibc's data for each thread.  SPARC needs at least glibc 2.20, 32-bit
PowerPC needs 2.19, and 64-bit PowerPC needs 2.18.  Released versions of
GCC only support this option on x86, 64-bit PowerPC and S/390.

Fibers are not available in Thumb-1, MIPS16 and microMIPS code, on 32-bit
SPARC, and with the ABIs n32 on MIPS and ILP32 on AArch64 and LoongArch.
They should also work with musl on other processors, and on other systems
with ELF files, such as FreeBSD, but this is not tested.  A program can
check the macro `__cpp_lib_experimental_fiber_context`, which the header
only defines if the target supports fibers.

## Performance:

The benchmark fibonacci.cc compares `fiber_context` with C++20 coroutines.
In both cases, a generator computes fib(n) recursively and passes the value
of each leaf of the recursion to its caller:

- With `fiber_context`, the whole recursion runs on one fiber.  For each
  value, the fiber switches to its caller, and the caller switches back.

- A coroutine can suspend itself, but not the functions that have called
  it.  Each call of the recursion is therefore a coroutine of its own.  The
  caller resumes the innermost one directly, like `std::generator` in C++23
  with `elements_of`, so that a value does not pass through the others.

The last column shows the time of the coroutines relative to the fiber:

|  n |  values | fiber_context [ns/value] | coroutines [ns/value] | relative |
|---:|--------:|-------------------------:|----------------------:|---------:|
|  2 |       2 |                    18.59 |                 38.04 |     2.05 |
|  3 |       3 |                    16.13 |                 41.66 |     2.58 |
|  4 |       5 |                    13.20 |                 46.11 |     3.49 |
|  5 |       8 |                    12.14 |                 48.53 |     4.00 |
| 10 |      89 |                    10.10 |                 55.35 |     5.48 |
| 15 |     987 |                     9.79 |                 55.31 |     5.65 |
| 20 |   10946 |                     9.93 |                 54.17 |     5.46 |
| 25 |  121393 |                    10.18 |                 54.05 |     5.31 |
| 30 | 1346269 |                    10.06 |                 53.55 |     5.32 |

From n = 8 on, a value takes about 10 ns with a fiber, including both
switches, and about 54 ns with coroutines.  The coroutines need more time,
because each call of the recursion has to create one.

For a small n, a fiber yields only a few values, so creating the fiber
makes up more of the time.  All fibers use one stack that the program
provides.  If the library allocates the stack, creating a fiber takes
about 6 microseconds longer, and the coroutines are faster up to n = 10.
They are also faster for a generator without recursion, which only needs
one coroutine.

The program ran on one core of an Intel Xeon E5-2620 v4 (x86-64, up to
3.0 GHz) under Linux 7.3.9, compiled with -O2 by the g++ from this
repository (GCC 17.0.0).  Each time is the shortest of 40 runs with
about 4 million values each.  The source is in the directory
libstdc++-v3/testsuite/performance/experimental/fiber_context, and the
program prints all n from 2 to 30.

## Bugs of GCC that this fork fixes

These bugs are in released versions of GCC and in trunk (r17-6836 or
later).  They are described here, because the creation of accounts for
GCC's Bugzilla is restricted.  The first twenty-four are in the compiler.
The other twelve are in the part of libgcc that supports -fsplit-stack.

The test programs for other CPUs than x86 ran in the emulator QEMU.
Their commands use the cross compilers of Debian and Ubuntu.

- Wrong code for exception handlers, fixed by commit [c563d30ef49]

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

- Overflow by large arguments, fixed by commit [b7660453842]

  With -fsplit-stack on x86, a function that passes a large structure
  by value can write beyond the end of its stack segment.

  At its start, the function checks whether the current segment has
  enough space.  It only counts its frame, but not the arguments that it
  pushes for its calls (`ix86_expand_split_stack_prologue` in
  gcc/config/i386/i386.cc).  The same happens with alloca, which does
  not leave enough space for the arguments of the next call
  (`split_stack_space_check` in gcc/config/i386/i386.md).

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  The
  option -maccumulate-outgoing-args avoids it.

  <details>
  <summary>Test program</summary>

  ```c
  /* args.c */
  struct args
  {
    char buf[50000];
  } a;

  __attribute__((noipa)) void
  f (struct args b)
  {
    asm volatile ("" : : "r" (&b) : "memory");
  }

  /* Only the argument of f needs much stack.  */
  __attribute__((noipa)) void
  g (void)
  {
    f (a);
  }

  /* Run g on a new stack segment.  */
  __attribute__((noipa)) void
  h (void)
  {
    char buf[20000];
    asm volatile ("" : : "r" (buf) : "memory");
    g ();
    asm volatile ("" : : "r" (buf) : "memory");
  }

  int
  main (void)
  {
    h ();
  }
  ```

  ```
  $ gcc -fsplit-stack args.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Overflow by aligned variables, fixed by commit [5eb75994e66]

  The stack check of -fsplit-stack on x86 can also be too small if a
  variable needs a larger alignment than the stack has.  The function
  then clears the low bits of the stack pointer, which can take almost
  as many bytes as the alignment has.  If the function also passes
  arguments on the stack or uses alloca, the check does not count these
  bytes.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  With
  small alignments, such as the 32 or 64 bytes of vectors, the reserve
  at the end of each segment hides it.  With 4096 bytes, a program can
  crash.

  <details>
  <summary>Test program</summary>

  ```c
  /* align.c */
  __attribute__((noipa)) void
  use (char *p, int a, int b, int c, int d, int e, int f)
  {
    *p = a + b + c + d + e + f;
  }

  /* The last argument of the call is passed on the stack.  */
  __attribute__((noipa)) void
  g (void)
  {
    char buf[64] __attribute__((aligned (1 << 20)));
    use (buf, 1, 2, 3, 4, 5, 6);
  }

  int
  main (void)
  {
    g ();
  }
  ```

  ```
  $ gcc -fsplit-stack align.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong variadic arguments on i386, fixed by commit [e7a029f3489]

  With -fsplit-stack, a 32-bit variadic function can read wrong
  arguments.  This happens if it runs on a new stack segment, if one of
  its variables needs a larger alignment than the stack has, and if it
  passes arguments on the stack.

  The variadic arguments stay on the old segment, and the function gets
  their address in the register ECX.  When it aligns the stack, it uses
  the same register for the address of the arguments that were copied to
  the new segment (`find_drap_reg` in gcc/config/i386/i386.cc).

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  In
  64-bit code, it only affects functions with the attribute
  preserve_none, which is new in GCC 16.

  <details>
  <summary>Test program</summary>

  ```c
  /* va.c */
  #include <stdarg.h>

  __attribute__((noipa)) void
  use (char *p)
  {
    *p = 0;
  }

  /* The buffer needs a new stack segment and a larger alignment.  */
  __attribute__((noipa)) int
  f (int n, ...)
  {
    char buf[20000] __attribute__((aligned (64)));
    va_list ap;
    use (buf);
    va_start (ap, n);
    n = va_arg (ap, int);
    va_end (ap);
    return n;
  }

  int
  main (void)
  {
    if (f (0, 1) != 1)
      __builtin_abort ();
  }
  ```

  ```
  $ gcc -m32 -fsplit-stack va.c
  $ ./a.out
  Aborted (core dumped)
  ```

  </details>

- Wrong variadic arguments with no_split_stack, fixed by commit
  [61f5d423731]

  With -fsplit-stack on x86, a variadic function with the attribute
  `no_split_stack` can read wrong arguments.

  A function with split stacks can run on a new stack segment, while its
  arguments are on the old one.  Variadic functions therefore put the
  address of these arguments into a register at their start, and
  `va_start` uses this register (`ix86_va_start` in
  gcc/config/i386/i386.cc).  It also does so in functions with this
  attribute, which do not set the register, so it contains garbage.  In
  64-bit code, only the arguments that are passed on the stack are wrong.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* nosplit.c */
  #include <stdarg.h>

  /* The last argument is passed on the stack.  */
  __attribute__((noipa, no_split_stack)) int
  last (int n, ...)
  {
    va_list ap;
    int res = 0;
    va_start (ap, n);
    while (n-- > 0)
      res = va_arg (ap, int);
    va_end (ap);
    return res;
  }

  int
  main (void)
  {
    if (last (6, 1, 2, 3, 4, 5, 6) != 6)
      __builtin_abort ();
  }
  ```

  ```
  $ gcc -fsplit-stack nosplit.c
  $ ./a.out
  Aborted (core dumped)
  ```

  </details>

- Internal error on PowerPC, fixed by commit [6991c2a2270]

  With -fsplit-stack and -fstack-clash-protection on 64-bit PowerPC, GCC
  can stop with an internal error, or the compiled program crashes.
  This happens if a function has a large frame and gets some of its
  arguments on the stack.

  At its start, the function accesses each page of its frame in a loop,
  and the register r12 contains the end address of the loop.  Right
  before the loop, the code for -fsplit-stack overwrites r12 with the
  address of the arguments (`emit_split_stack_prologue` in
  gcc/config/rs6000/rs6000-logue.cc).  With optimization, GCC fails when
  it creates the unwind information for this code.  Without
  optimization, the loop does not end, and the program crashes when it
  leaves the stack.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  In
  Ubuntu, GCC enables -fstack-clash-protection by default.

  <details>
  <summary>Test program</summary>

  ```c
  /* clash.c */
  struct args
  {
    char buf[100];
  } a;

  __attribute__((noipa)) void
  use (char *p)
  {
    *p = 0;
  }

  /* The frame is large, and a part of b is passed on the stack.  */
  __attribute__((noipa)) int
  f (struct args b)
  {
    char buf[100000];
    use (buf);
    return b.buf[99];
  }

  int
  main (void)
  {
    return f (a);
  }
  ```

  ```
  $ powerpc64le-linux-gnu-gcc -O2 -fsplit-stack -fstack-clash-protection clash.c
  during RTL pass: dwarf2
  clash.c: In function 'f':
  clash.c:20:1: internal compiler error: in dwarf2out_frame_debug_expr, at dwarf2cfi.cc:1844
  ```

  </details>

- Wrong arguments after a jump on PowerPC, fixed by commit [a112b2072e5]

  With -fsplit-stack and optimization on 64-bit PowerPC, a function can
  get wrong arguments if another function ends with a call of it.

  GCC turns such a call into a jump.  The arguments that do not fit into
  registers then replace those of the calling function on the stack.  If
  this function runs on a new stack segment, its arguments are on the old
  one, but the called function looks for its arguments on the new one.
  GCC does not take this into account (`rs6000_function_ok_for_sibcall` in
  gcc/config/rs6000/rs6000-logue.cc).  The called function reads garbage,
  or the program crashes.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* tail.c */

  /* The last argument is passed on the stack.  */
  __attribute__((noipa)) int
  last (int a, int b, int c, int d, int e, int f, int g, int h, int i)
  {
    return i;
  }

  /* The buffer needs a new stack segment.  The call is a jump.  */
  __attribute__((noipa)) int
  call (int a, int b, int c, int d, int e, int f, int g, int h, int i)
  {
    volatile char buf[20000];
    buf[0] = 0;
    return last (a, b, c, d, e, f, g, h, i);
  }

  int
  main (void)
  {
    if (call (1, 2, 3, 4, 5, 6, 7, 8, 9) != 9)
      __builtin_trap ();
  }
  ```

  ```
  $ powerpc64le-linux-gnu-gcc -O2 -fsplit-stack tail.c
  $ qemu-ppc64le -L /usr/powerpc64le-linux-gnu a.out
  qemu: uncaught target signal 5 (Trace/breakpoint trap) - core dumped
  Trace/breakpoint trap (core dumped)
  ```

  </details>

- Wrong arguments in small functions on PowerPC, fixed by commit
  [8f6de667726]

  With -fsplit-stack and optimization on 64-bit PowerPC, a function can
  read wrong arguments if it has no stack frame and ends with a call of
  another function, which GCC turns into a jump.

  Since GCC 11, such a function also checks at its start whether the stack
  segment has enough space, and it can continue on a new one.  Its
  arguments on the stack are on the old segment then.  GCC only takes this
  into account if the function has a frame (`emit_split_stack_prologue` in
  gcc/config/rs6000/rs6000-logue.cc).

  This is rare, because the function only gets a new segment if its caller
  has already used up the old one.  That can happen if the caller was
  compiled without -fsplit-stack, or if the program runs the function on
  another stack, as the test program does.

  All tested versions since GCC 11 have this bug (11.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* small.c */
  #include <stdio.h>
  #include <ucontext.h>

  __attribute__((noipa)) void
  print (int i)
  {
    printf ("%d\n", i);
  }

  /* This function has no stack frame, and i is passed on the stack.  */
  __attribute__((noipa)) void
  start (int a, int b, int c, int d, int e, int f, int g, int h, int i)
  {
    print (i);
  }

  /* Run start on another stack.  It allocates a segment, because this
     stack is below the limit of the initial one.  */
  int
  main (void)
  {
    static char stack[100000];
    static ucontext_t old, new;
    getcontext (&new);
    new.uc_stack.ss_sp = stack;
    new.uc_stack.ss_size = sizeof (stack);
    new.uc_link = &old;
    makecontext (&new, (void (*) (void)) start, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9);
    swapcontext (&old, &new);
  }
  ```

  ```
  $ powerpc64le-linux-gnu-gcc -O2 -fsplit-stack small.c
  $ qemu-ppc64le -L /usr/powerpc64le-linux-gnu a.out
  0
  ```

  </details>

- Ignored option -fuse-ld on PowerPC, fixed by commit [c242a7dc4d9]

  With -fsplit-stack on 64-bit PowerPC, GCC can ignore the option -fuse-ld
  and link the program with gold.

  If gold was available when GCC was built, GCC selects it for programs
  with split stacks.  It adds the option -fuse-ld=gold after those of the
  user, and the last one wins (`STACK_SPLIT_SPEC` in gcc/gcc.cc).

  All tested versions that were built with gold have this bug (GCC 9.5 to
  14.2 of Ubuntu 24.04, and trunk).  Newer packages of Debian and Ubuntu
  were built without gold and do not select a linker.

  <details>
  <summary>Test program</summary>

  ```
  $ powerpc64le-linux-gnu-gcc -fsplit-stack -fuse-ld=bfd -Wl,--version \
      -x c /dev/null 2>/dev/null | head -1
  GNU gold (GNU Binutils for Ubuntu 2.42) 1.16
  ```

  </details>

- Uncaught exceptions on MIPS and SPARC, fixed by commit [6a61d6186d7]

  If a C++ program for MIPS or 64-bit SPARC is compiled with -g, -flto
  and -flto-partition=none, an exception can terminate it, although the
  program would catch the exception.

  The unwinder needs the section .eh_frame, but the program only
  contains .debug_frame, which is for debuggers.  GCC decides at the
  start of its output whether .eh_frame is necessary
  (`dwarf2out_assembly_start` in gcc/dwarf2out.cc).  With -flto,
  -fexceptions is an option of each function, but GCC checks the options
  that apply outside of functions.  They do not contain -fexceptions any
  more if GCC has already read the code of a function, for example to
  compare it with another one.

  All tested versions have this bug on MIPS (GCC 9.5 to 16.1 and trunk).
  On SPARC, GCC 9.5 to 16.2 have it, but not trunk, which always creates
  .eh_frame there.  Released versions already do so on x86-64 and
  AArch64.

  <details>
  <summary>Test program</summary>

  ```c++
  // lto.C
  __attribute__((noinline)) void
  f ()
  {
    throw 1;
  }

  // GCC compares the code of f and g, because they look the same.
  __attribute__((noinline)) void
  g ()
  {
    throw 1;
  }

  int
  main ()
  {
    try { f (); }
    catch (int) { }
    try { g (); }
    catch (int) { }
  }
  ```

  ```
  $ mips-linux-gnu-g++ -O2 -g -flto -flto-partition=none lto.C
  $ qemu-mips -L /usr/mips-linux-gnu a.out
  terminate called after throwing an instance of 'int'
  qemu: uncaught target signal 6 (Aborted) - core dumped
  Aborted (core dumped)
  ```

  </details>

- Crash of pthread_exit on Arm, fixed by commit [df648c1f046]

  If a C++ program for 32-bit Arm is compiled with -flto, it can be
  terminated when a thread calls pthread_exit or is canceled.  This
  happens if the thread has to destroy objects in more than one
  function.  It also happened when unwind() ended a fiber.

  On this target, the code that destroys the objects of a function has
  to end with a call of `__cxa_end_cleanup`.  The C++ front end marks
  this code, but the mark gets lost with -flto, and the code ends with a
  call of `_Unwind_Resume` instead (`lower_resx` in gcc/tree-eh.cc).
  The C++ library then assumes that it still destroys the objects of the
  first function, and it terminates the program in the second one.
  Exceptions of C++ still work.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c++
  // exit.C
  #include <pthread.h>
  #include <stdio.h>

  struct S
  {
    ~S () { puts ("destroyed"); }
  };

  // pthread_exit destroys s in both calls of f.
  __attribute__((noipa)) void
  f (int i)
  {
    S s;
    if (i == 2)
      pthread_exit (nullptr);
    f (i + 1);
  }

  int
  main ()
  {
    f (1);
  }
  ```

  ```
  $ arm-linux-gnueabihf-g++ -O2 -flto exit.C
  $ qemu-arm -L /usr/arm-linux-gnueabihf a.out
  destroyed
  terminate called without an active exception
  qemu: uncaught target signal 6 (Aborted) - core dumped
  Aborted (core dumped)
  ```

  </details>

- Wrong addresses on Alpha, fixed by commit [3d229c4ce33]

  With -msmall-data, a function can access a wrong address instead of a
  small global variable.

  With this option, functions access small variables relative to the
  global pointer, the register $29.  Each module of a program has a
  global pointer of its own, so a function has to set it before it uses
  it.  GCC does not do this if the function only accesses small
  variables with atomic operations or asm statements
  (`alpha_does_function_need_gp` in gcc/config/alpha/alpha.cc).  Without
  optimization, simple loads and stores are affected, too.  The function
  then uses the global pointer of its caller, which is wrong if the
  caller is in another module, such as the C library.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* gp.c */
  #include <stdlib.h>

  static int n;

  /* The C library calls this function.  */
  int
  compare (const void *a, const void *b)
  {
    __atomic_fetch_add (&n, 1, __ATOMIC_RELAXED);
    return 0;
  }

  int
  main (void)
  {
    int a[2] = { 1, 2 };
    qsort (a, 2, sizeof (int), compare);
    if (n != 1)
      abort ();
  }
  ```

  ```
  $ alpha-linux-gnu-gcc -O2 -msmall-data gp.c
  $ qemu-alpha -L /usr/alpha-linux-gnu a.out
  qemu: uncaught target signal 6 (Aborted) - core dumped
  Aborted (core dumped)
  ```

  </details>

- Wrong addresses on SPARC, fixed by commit [332a9529c4f]

  If a program for 64-bit SPARC is linked with -flto and
  -flto-partition=none, it can use wrong addresses and crash.  This
  happens if its objects were compiled with -fPIC or -fPIE, but the
  program is not linked with -pie.

  The linker tells GCC that the program runs at a fixed address, so GCC
  does not generate position-independent code for it.  However, GCC
  still calls the assembler with the option -K PIC (`ASM_SPEC` in
  gcc/config/sparc/linux64.h).  The assembler then uses the offset of an
  entry in the global offset table instead of the address of a variable.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  The
  test needs -no-pie, because GCC links with -pie by default in Debian.

  <details>
  <summary>Test program</summary>

  ```c
  /* pic.c */
  volatile int n = 1;

  int
  main (void)
  {
    if (n != 1)
      __builtin_abort ();
  }
  ```

  ```
  $ sparc64-linux-gnu-gcc -O2 -fPIC -flto -flto-partition=none -no-pie pic.c
  $ qemu-sparc64 -L /usr/sparc64-linux-gnu a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong argument of a tail call on MIPS, fixed by commit [a42470c525e]

  With -O2 on 64-bit MIPS, a function with a large frame can pass a wrong
  argument if its last action is a call with more than four arguments.

  The end of such a function adds the size of the frame to the stack
  pointer.  It uses the register $8 for this (`MIPS_EPILOGUE_TEMP_REGNUM`
  in gcc/config/mips/mips.h).  But $8 is also the register for the fifth
  argument, and the arguments of the call are already in their registers.

  All tested versions have this bug (GCC 9.4 to 14.2 and trunk).  32-bit
  programs are not affected, because their ABI passes the fifth argument
  on the stack.

  <details>
  <summary>Test program</summary>

  ```c
  /* tailcall.c */
  #include <stdio.h>

  __attribute__((noipa)) int
  last (int a, int b, int c, int d, int e)
  {
    return e;
  }

  __attribute__((noipa)) int
  f (int a, int b, int c, int d, int e)
  {
    volatile char buf[100000];
    buf[0] = 0;
    return last (a, b, c, d, e);
  }

  int
  main (void)
  {
    printf ("%d\n", f (1, 2, 3, 4, 5));
  }
  ```

  ```
  $ mips64el-linux-gnuabi64-gcc -O2 tailcall.c
  $ qemu-mips64el -L /usr/mips64el-linux-gnuabi64 a.out
  100000
  ```

  The correct output is 5.

  </details>

- Wrong variables in nested functions with -pg on MIPS, fixed by commit
  [49161ff007a]

  With -pg, a nested function can read wrong values from the variables of
  the function around it.

  Each function calls `_mcount` first.  The code around this call keeps
  the pointer to the outer function in the register $2, which `_mcount`
  preserves (`mips_function_profiler` in gcc/config/mips/mips.cc).  But
  the first call goes through the dynamic loader, which changes $2.

  All tested versions have this bug (GCC 9.4 to 14.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* chain.c */
  #include <stdio.h>

  __attribute__((no_instrument_function)) int
  main (void)
  {
    int x = 42;

    __attribute__((noipa)) int
    nested (void)
    {
      return x;
    }

    printf ("%d\n", nested ());
  }
  ```

  ```
  $ mips64el-linux-gnuabi64-gcc -pg chain.c
  $ qemu-mips64el -L /usr/mips64el-linux-gnuabi64 a.out
  1740504992
  ```

  The correct output is 42.

  </details>

- Warnings of the assembler on MIPS, fixed by commit [58a768cbb4f]

  With -fstack-check, the assembler can print warnings about correct code.

  The loop that checks a large frame tells the assembler not to expand
  macros, but the code behind it does not allow them again
  (`mips_output_probe_stack_range` in gcc/config/mips/mips.cc).  The
  assembler then warns about each macro in the rest of the file.

  All tested versions have this bug (GCC 9.4 to 14.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* macro.c */
  __attribute__((noipa)) void
  use (char *p)
  {
  }

  int
  main (void)
  {
    char buf[100000];
    use (buf);
  }
  ```

  ```
  $ mips64el-linux-gnuabi64-gcc -O2 -fstack-check -mno-explicit-relocs macro.c
  /tmp/ccmApEoF.s: Assembler messages:
  /tmp/ccmApEoF.s:70: Warning: macro instruction expanded into multiple instructions
  ```

  </details>

- Wrong arguments with -fstack-clash-protection on SPARC, fixed by commit
  [07fc654b3d0]

  With -fstack-clash-protection and -frename-registers, a function with a
  large frame can get wrong arguments.

  The code that touches each page of the frame runs before the `save`
  instruction, so the arguments are still in the registers %o0 to %o5.
  For the compiler, they are already in %i0 to %i5.  The option
  -frename-registers can therefore replace %g4, which this code uses, by
  one of the registers with arguments (`HARD_REGNO_RENAME_OK` in
  gcc/config/sparc/sparc.h).

  All tested versions have this bug (GCC 9.5 to 14.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* probe.c */
  #include <stdio.h>

  __attribute__((noipa)) void
  use (char *p)
  {
  }

  __attribute__((noipa)) int
  f (int x)
  {
    __attribute__((noipa)) int
    nested (int a, int b, int c, int d, int e, int f)
    {
      char buf[100000];
      use (buf);
      return a + b + c + d + e + f + x;
    }

    return nested (1, 2, 3, 4, 5, 6);
  }

  int
  main (void)
  {
    printf ("%d\n", f (7));
  }
  ```

  ```
  $ sparc64-linux-gnu-gcc -O2 -fstack-clash-protection -frename-registers \
      -mno-app-regs probe.c
  $ qemu-sparc64 -L /usr/sparc64-linux-gnu a.out
  1035915292
  ```

  The correct output is 28.

  </details>

- Crash of nested functions on Arm, fixed by commits [d774a226c15] and
  [b6a924cf6e7]

  With -fstack-clash-protection, a nested function with four words of
  arguments crashes or reads wrong variables of the function around it.

  The code at the start of this function needs the register ip, which
  contains the pointer to the outer function.  All registers for arguments
  are in use, so it stores the pointer on the stack.  To read it again, it
  uses the frame pointer, which the function does not have or sets later
  (`arm_expand_prologue` in gcc/config/arm/arm.cc).  If an argument is
  partly in registers and partly on the stack, the frame pointer also gets
  a wrong value.

  All tested versions have this bug (GCC 9.5 to 14.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* nested.c */
  #include <stdio.h>

  __attribute__((noipa)) int
  f (int x)
  {
    __attribute__((noipa)) int
    nested (int a, int b, int c, int d)
    {
      return a + b + c + d + x;
    }

    return nested (1, 2, 3, 4);
  }

  int
  main (void)
  {
    printf ("%d\n", f (5));
  }
  ```

  ```
  $ arm-linux-gnueabihf-gcc -O2 -fstack-clash-protection nested.c
  $ qemu-arm -L /usr/arm-linux-gnueabihf a.out
  qemu: uncaught target signal 11 (Segmentation fault) - core dumped
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong variadic argument in nested functions on Arm, fixed by commit
  [892913a9d81]

  With -marm and -mapcs-frame, a nested variadic function can read a wrong
  value instead of one of its arguments.

  The start of the function saves the pointer to the outer function in the
  register r3 for a short time.  But r3 can contain an argument that the
  function has not stored yet (`arm_expand_prologue` in
  gcc/config/arm/arm.cc).

  All tested versions have this bug (GCC 9.5 to 14.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* varargs.c */
  #include <stdarg.h>
  #include <stdio.h>

  __attribute__((noipa)) int
  f (int x)
  {
    __attribute__((noipa)) int
    sum (int n, ...)
    {
      va_list ap;
      int s = x;

      va_start (ap, n);
      for (int i = 0; i < n; i++)
        s += va_arg (ap, int);
      va_end (ap);
      return s;
    }

    return sum (4, 1, 2, 3, 4);
  }

  int
  main (void)
  {
    printf ("%d\n", f (5));
  }
  ```

  ```
  $ arm-linux-gnueabihf-gcc -marm -mapcs-frame varargs.c
  $ qemu-arm -L /usr/arm-linux-gnueabihf a.out
  1082133748
  ```

  The correct output is 15.

  </details>

- Wrong arguments after `__builtin_apply`, fixed by commit [a9a8d961a20]

  With -fsplit-stack, a function that forwards its arguments with
  `__builtin_apply` can pass wrong values.

  `__builtin_apply` needs space for a copy of the arguments directly below
  the frame.  Close to the end of a stack segment, GCC gets this space
  from the heap instead, as for a large array of variable size.  The
  arguments are then stored in the frame and overwrite other data
  (`expand_builtin_apply` in gcc/builtins.cc).

  On S/390, all tested versions have this bug (GCC 9.5 to 14.2 and trunk).
  On 64-bit PowerPC, this program only shows it with GCC 14.2.  On x86, it
  works.

  <details>
  <summary>Test program</summary>

  ```c
  /* apply.c */
  #include <stdio.h>

  __attribute__((noipa)) void
  use (char *p)
  {
  }

  __attribute__((noipa)) long
  sum (long a, long b, long c, long d, long e, long f, long g, long h,
       long i, long j, long k, long l)
  {
    return a + b + c + d + e + f + g + h + i + j + k + l;
  }

  /* Call the function SUM with the same arguments.  */
  __attribute__((noipa)) long
  forward (long a, long b, long c, long d, long e, long f, long g, long h,
           long i, long j, long k, long l)
  {
    void *args = __builtin_apply_args ();
    __builtin_return (__builtin_apply ((void (*) ()) sum, args, 128));
  }

  /* Do this at each distance from the end of the stack segment.  */
  __attribute__((noipa)) void
  f (int n)
  {
    char buf[16];
    use (buf);
    long s = forward (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    if (s != 78)
      printf ("%ld\n", s);
    if (n > 0)
      f (n - 1);
    use (buf);
  }

  int
  main (void)
  {
    f (2000);
  }
  ```

  ```
  $ s390x-linux-gnu-gcc -O2 -fsplit-stack apply.c
  $ qemu-s390x -L /usr/s390x-linux-gnu a.out
  143412891819696
  69507982754508108
  280967448211953
  ...
  ```

  The program should print nothing.

  </details>

- Wrong variadic arguments in the large code model, fixed by commit
  [debd4600a20]

  With -fsplit-stack, -mcmodel=large and -fPIC on x86-64, a variadic
  function reads wrong arguments, or the program crashes.

  The stack check passes the address of the variadic arguments in %r11.
  But the function first computes the address of the global offset table,
  and uses the same register for this (`ix86_init_pic_reg` in
  gcc/config/i386/i386.cc).

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* large.c */
  #include <stdarg.h>
  #include <stdio.h>

  __attribute__((noipa)) void
  use (char *p)
  {
  }

  __attribute__((noipa)) int
  sum (int n, ...)
  {
    char buf[300];
    va_list ap;
    int s = 0;

    use (buf);
    va_start (ap, n);
    for (int i = 0; i < n; i++)
      s += va_arg (ap, int);
    va_end (ap);
    return s;
  }

  int
  main (void)
  {
    printf ("%d\n", sum (10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
  }
  ```

  ```
  $ gcc -O2 -mcmodel=large -fPIC -fsplit-stack large.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Missing calls in profiles, fixed by commits [8638ed98210] and [33afced1652]

  With -O2 -pg and -fsplit-stack, gprof does not show the calls of
  functions that check their stack.

  The call of the profiler comes after the start code of the function.  The
  stack check is a part of this start code, and the code that gets a new
  stack segment is often at the end of the function.  GCC then moves the
  call of the profiler there (`reposition_prologue_and_epilogue_notes` in
  gcc/function.cc), so that it only runs if the function needs a new
  segment.  In variadic functions on x86-64, this call also overwrites the
  address of the arguments in %r11.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  Many versions
  for x86-64 use the option -mfentry by default, which avoids it.

  <details>
  <summary>Test program</summary>

  ```c
  /* profile.c */
  __attribute__((noipa)) void
  use (char *p)
  {
  }

  __attribute__((noipa)) void
  f (void)
  {
    char buf[300];
    use (buf);
  }

  int
  main (void)
  {
    for (int i = 0; i < 1000; i++)
      f ();
  }
  ```

  ```
  $ gcc -O2 -pg -mno-fentry -fno-shrink-wrap -fsplit-stack profile.c
  $ ./a.out
  $ gprof -b -p a.out
  ...
   time   seconds   seconds    calls  Ts/call  Ts/call  name
  ```

  The table is empty.  Without -fsplit-stack, it shows 1000 calls of f and
  of use.

  </details>

- Crash with -fstack-check, fixed by commit [06d302355ad]

  A program that is compiled with -fsplit-stack and -fstack-check can crash.

  With -fstack-check, each function touches the stack a few kilobytes below
  its frame.  Close to the end of a stack segment, this is an address
  outside of the segment.  The fix turns -fstack-check off and prints a
  warning (`process_options` in gcc/toplev.cc), because the functions check
  their stack anyway.

  All tested versions and CPUs have this bug (GCC 9.5 to 16.2 and trunk;
  x86, 64-bit PowerPC and S/390).  Whether a program crashes depends on what
  is at this address.  Compilers that use -fstack-clash-protection by
  default, as in Ubuntu, need -fno-stack-clash-protection, too, because they
  ignore -fstack-check otherwise.

  <details>
  <summary>Test program</summary>

  ```c
  /* check.c */
  __attribute__((noipa)) void
  use (char *p)
  {
  }

  __attribute__((noipa)) void
  f (int n)
  {
    char buf[100];
    use (buf);
    if (n > 0)
      f (n - 1);
    use (buf);
  }

  int
  main (void)
  {
    f (10000);
  }
  ```

  ```
  $ gcc -fsplit-stack -fstack-check check.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash of static programs with ifunc resolvers, fixed by commit [4cc0f541004]

  With -fsplit-stack and -static, a program can crash before it calls main.
  This happens if it contains an ifunc resolver, which is a function that
  chooses the code of another function when the program starts.  The
  attribute `ifunc` names such a resolver, and for the attribute
  `target_clones`, GCC creates one.

  A resolver checks the stack like any other function.  The limit of the
  stack is in glibc's data for each thread, and the thread pointer contains
  the address of this data.  But in a static program, glibc calls the
  resolvers before it sets the thread pointer, so the check reads from an
  invalid address.  The fix removes the check from the resolvers.  If they
  call other functions of the program, these still need the attribute
  `no_split_stack`.

  All tested versions have this bug with glibc 2.23 to 2.43 (GCC 9.5 to 16.2
  and trunk; x86 and S/390).  With glibc 2.44, the test passes, because this
  version sets the thread pointer first.  On 64-bit PowerPC, the test fails
  with glibc 2.23, but not with glibc 2.27 or later.  The attribute
  `no_split_stack` avoids the crash, but not for the resolvers that GCC
  creates.

  <details>
  <summary>Test program</summary>

  ```c
  /* ifunc.c */
  static int
  f1 (void)
  {
    return 0;
  }

  /* The resolver of f, which needs a few bytes of stack.  */
  static int (*resolver (void)) (void)
  {
    volatile int i = 0;
    return f1;
  }

  int f (void) __attribute__((ifunc ("resolver")));

  int
  main (void)
  {
    return f ();
  }
  ```

  ```
  $ gcc -fsplit-stack -static ifunc.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash on i386, fixed by commit [1d7f3f8b5d9]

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
  commit ([2fe76d65aff]) enlarges it to 3584 bytes, because an exception
  thrown close to the end of a segment can need 3000 bytes.  Another one
  ([3f5dd0d0e27]) enlarges it to 4352 bytes, because pthread_exit can need
  3700 bytes.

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

- Leaked guard pages, fixed by commit [02f8189a84f]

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

- Wrong arguments with -fcf-protection, fixed by commit [d9f35ed7eb1]

  With -fsplit-stack and -fcf-protection=branch, a variadic function can
  read wrong arguments.  This happens if it calls code that was compiled
  without -fsplit-stack, such as the C library, and if the program is
  linked with gold or lld.

  These linkers let the function call `__morestack_non_split` instead of
  `__morestack`.  If there is enough space, `__morestack_non_split`
  returns without a new segment.  It must not do so in variadic
  functions.  It recognizes them by the instruction after the call
  (libgcc/config/i386/morestack.S), but -fcf-protection=branch puts an
  ENDBR instruction in front of it.  On x32, this happens even without
  this option, because the instruction has another encoding there.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  In
  Ubuntu 22.04, GCC enables the option by default.  The functions of the
  test program are static, because gold and lld reject such functions if
  they start with an ENDBR instruction.

  <details>
  <summary>Test program</summary>

  ```c
  /* cet.c */
  #include <stdarg.h>
  #include <stdio.h>

  __attribute__((noipa)) static void
  f (int n, ...)
  {
    va_list ap;
    va_start (ap, n);
    while (n-- > 0)
      printf ("%d ", va_arg (ap, int));
    va_end (ap);
  }

  /* Run f on a new stack segment.  */
  __attribute__((noipa)) static void
  g (void)
  {
    char buf[20000];
    sprintf (buf, "arguments:");
    puts (buf);
    f (8, 1, 2, 3, 4, 5, 6, 7, 8);
  }

  int
  main (void)
  {
    g ();
  }
  ```

  ```
  $ gcc -O2 -fsplit-stack -fcf-protection=branch -fuse-ld=gold cet.c
  $ ./a.out
  arguments:
  1 2 3 4 5 0 -2015139967 -2012447520
  ```

  </details>

- Stack segments smaller than requested, fixed by commit [7a89d0206ef]

  `__splitstack_makecontext` can return a smaller stack than the program
  requests, and a function with -fsplit-stack can get less stack than it
  needs.

  There are two causes in `allocate_segment` in
  libgcc/generic-morestack.c.  If the requested size is just below the
  smallest size of a segment, the function does not count the header of
  the segment, so that up to 56 bytes are missing.  It also calculates
  with 32-bit numbers.  If a program requests 4 GiB or more, the segment
  is much too small, and a function with such a frame crashes.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* size.c */
  #include <stdio.h>

  void *__splitstack_makecontext (size_t, void *[10], size_t *);
  void __splitstack_releasecontext (void *[10]);

  static int
  test (size_t requested)
  {
    void *context[10];
    size_t size;
    __splitstack_makecontext (requested, context, &size);
    __splitstack_releasecontext (context);
    if (size < requested)
      printf ("requested %zu bytes, got %zu\n", requested, size);
    return size < requested;
  }

  int
  main (void)
  {
    size_t n = 1;
    while (n < 100000 && !test (n))
      n++;
    return test ((size_t) 5 << 30) || n < 100000;
  }
  ```

  ```
  $ gcc -O2 size.c
  $ ./a.out
  requested 12233 bytes, got 12232
  requested 5368709120 bytes, got 1073745864
  ```

  </details>

- Crash with exceptions and a shadow stack, fixed by commit [2787b7cab93]

  A program can use a shadow stack if it is compiled with
  -fcf-protection=return or -fcf-protection=full.  This second stack
  only contains the return addresses, and the CPU compares them with
  those on the normal stack.  If the program is also compiled with
  -fsplit-stack, it crashes when an exception leaves a stack segment.

  When the unwinder leaves a function, it also removes the return
  address from the shadow stack.  It misses the one of `__morestack`,
  because the unwind information of this function skips it
  (libgcc/config/i386/morestack.S).  Then the addresses on both stacks
  differ.  Since GCC 13, the unwinder notices this and aborts the
  program.  With older versions, it crashes at a later RET instruction.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).  So
  far, it only affects a few programs, because glibc does not enable the
  shadow stack unless GLIBC_TUNABLES is set as below.  It also needs a
  64-bit program, a CPU with shadow stacks, Linux 6.6 or later, and
  glibc 2.39 or later.  The tests ran in the emulator Bochs with Linux
  7.3.9 and glibc 2.44.

  <details>
  <summary>Test program</summary>

  ```c++
  // throw.C
  __attribute__((noipa)) void
  use (char *)
  {
  }

  // Allocate a stack segment that is larger than f needs.  It then also
  // has enough space for throwing the exception.
  __attribute__((noipa)) void
  g ()
  {
    char buf[4000000];
    use (buf);
  }

  // Run on the segment of g, which libgcc uses again.
  __attribute__((noipa)) void
  f ()
  {
    char buf[2000000];
    use (buf);
    throw 1;
  }

  int
  main ()
  {
    g ();
    try { f (); }
    catch (int) { return 0; }
  }
  ```

  ```
  $ g++ -fsplit-stack -fcf-protection=return throw.C
  $ GLIBC_TUNABLES=glibc.cpu.hwcaps=SHSTK ./a.out
  Aborted (core dumped)
  ```

  </details>

- Crash with lld and a shadow stack, fixed by commit [c84252d9844]

  If a program with -fsplit-stack is linked with lld and uses a shadow
  stack, it can crash as soon as it calls code that was compiled without
  -fsplit-stack, such as the C library.

  lld lets a function that calls such code call `__morestack_non_split`
  instead of `__morestack`.  If there is enough space,
  `__morestack_non_split` returns without a new segment.  It has to skip
  the RET instruction after the call, and it does so by changing its
  return address (libgcc/config/i386/morestack.S).  The CPU does not
  allow this with a shadow stack.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk, with lld
  23.1.7).  gold uses the same function, but the programs that it links
  run without a shadow stack.  GNU ld does not use it.

  <details>
  <summary>Test program</summary>

  ```c
  /* library.c */
  #include <unistd.h>

  /* The C library is not compiled with -fsplit-stack.  */
  __attribute__((noipa)) void
  f (void)
  {
    getpid ();
  }

  int
  main (void)
  {
    getpid ();
    f ();
  }
  ```

  ```
  $ gcc -fsplit-stack -fcf-protection=return -fuse-ld=lld library.c
  $ GLIBC_TUNABLES=glibc.cpu.hwcaps=SHSTK ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash with exceptions on POWER10, fixed by commit [479c8441f42]

  If a program is compiled with -fsplit-stack and -mcpu=power10, it can
  crash when an exception leaves a stack segment.  This also happens
  with pthread_exit, and it happened when unwind() ended a fiber.

  The register r2 contains the address of the table that a module uses
  to call functions in other modules.  Code for POWER10 does not need
  this register and does not preserve it.  `__morestack` therefore sets
  it before it calls other functions, but not in the part that runs when
  an exception leaves the segment (libgcc/config/rs6000/morestack.S).
  There, r2 can still have the value of another library, and the call of
  `_Unwind_Resume` jumps to a wrong address.

  All tested versions that support POWER10 have this bug (GCC 10.5 to
  16.2 and trunk).

  <details>
  <summary>Test program</summary>

  The program is throw.C from "Crash with exceptions and a shadow stack".

  ```
  $ powerpc64le-linux-gnu-g++ -fsplit-stack -mcpu=power10 throw.C
  $ qemu-ppc64le -cpu power10 -L /usr/powerpc64le-linux-gnu a.out
  qemu: uncaught target signal 11 (Segmentation fault) - core dumped
  Segmentation fault (core dumped)
  ```

  </details>

- Overflow by register arguments on PowerPC, fixed by commit
  [9719a0735fb]

  With -fsplit-stack and optimization on big-endian 64-bit PowerPC, a
  function can write beyond the end of its stack segment.

  With this ABI (ELFv1), the frame of a function has space for the
  arguments that it passes in registers, and the called function may store
  them there.  If a function runs on a new stack segment and ends with a
  call of another one, GCC turns this call into a jump.  The called
  function then finds the frame of `__morestack`, which does not have this
  space (PARAMS in libgcc/config/rs6000/morestack.S).  It stores its
  arguments behind the end of the segment, and the program crashes or
  overwrites other data.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).
  Little-endian programs are not affected, because their ABI (ELFv2) only
  provides this space if arguments are passed on the stack.

  <details>
  <summary>Test program</summary>

  ```c
  /* save.c */
  __attribute__((noipa)) void
  use (long *p)
  {
  }

  /* This function stores its argument in the frame of its caller.  */
  __attribute__((noipa)) void
  store (long a)
  {
    use (&a);
  }

  /* The buffer needs a new stack segment.  The call is a jump.  */
  __attribute__((noipa)) void
  call (long a)
  {
    volatile char buf[2000000];
    buf[0] = 0;
    store (a);
  }

  int
  main (void)
  {
    call (1);
  }
  ```

  ```
  $ powerpc64-linux-gnu-gcc -O2 -fsplit-stack save.c
  $ qemu-ppc64 -L /usr/powerpc64-linux-gnu a.out
  qemu: uncaught target signal 11 (Segmentation fault) - core dumped
  Segmentation fault (core dumped)
  ```

  </details>

- Crash while unwinding leaves a stack segment, fixed by commit
  [0df912e316b]

  With -fsplit-stack, a program can crash while an exception, or the end of
  a thread, unwinds the stack.

  When the unwinder leaves a function that ran on a new stack segment, the
  cleanup code of `__morestack` marks this segment as free.  But the
  unwinder goes on running on it.  The next function that needs a new
  segment gets the same one and overwrites the data of the unwinder.  This
  can be a signal handler, or the stop function of a forced unwinding, as
  in this test.

  All tested versions and CPUs have this bug (GCC 9.5 to 16.2 and trunk;
  x86, 64-bit PowerPC and S/390).

  <details>
  <summary>Test program</summary>

  ```c
  /* forced.c */
  #include <stdlib.h>
  #include <string.h>
  #include <unwind.h>

  struct _Unwind_Exception exception;

  __attribute__((noipa)) void
  use (char *p)
  {
    memset (p, 1, 3000);
  }

  /* The unwinder calls this for each function that it leaves.  */
  _Unwind_Reason_Code
  stop (int version, _Unwind_Action actions, _Unwind_Exception_Class cls,
        struct _Unwind_Exception *exc, struct _Unwind_Context *context,
        void *arg)
  {
    char buf[3000];
    use (buf);
    if (actions & _UA_END_OF_STACK)
      exit (0);
    return _URC_NO_REASON;
  }

  /* The calls need several stack segments.  */
  __attribute__((noipa)) void
  f (int n)
  {
    char buf[3000];
    use (buf);
    if (n > 0)
      f (n - 1);
    else
      _Unwind_ForcedUnwind (&exception, stop, NULL);
    use (buf);
  }

  int
  main (void)
  {
    f (100);
  }
  ```

  ```
  $ gcc -fexceptions -fsplit-stack forced.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

- Crash after a signal on PowerPC, fixed by commit [d05781a7c44]

  With -fsplit-stack on 64-bit PowerPC, a program can crash after a signal
  handler has returned.

  `__morestack` blocks signals while it releases a stack segment.  But it
  unblocks them before it goes back to the old stack
  (libgcc/config/rs6000/morestack.S).  If a signal arrives at this moment,
  and its handler needs a new stack segment, the handler gets the one on
  which `__morestack` still runs, and overwrites its data.

  All tested versions have this bug (GCC 9.5 to 14.2 and trunk).  In the
  emulator QEMU 10.0, this program crashes in each run, but not in QEMU 6.2.

  <details>
  <summary>Test program</summary>

  ```c
  /* signal.c */
  #include <signal.h>
  #include <string.h>
  #include <sys/time.h>

  volatile sig_atomic_t count;

  __attribute__((noipa)) void
  use (char *p, int c)
  {
    memset (p, c, 2000);
  }

  void
  handler (int sig)
  {
    char buf[2000];
    use (buf, 1);
    count = count + 1;
  }

  /* Each call needs a new stack segment.  */
  __attribute__((noipa)) void
  f (void)
  {
    char buf[2000000];
    use (buf, 2);
  }

  int
  main (void)
  {
    struct itimerval timer = { { 0, 50 }, { 0, 50 } };
    signal (SIGALRM, handler);
    setitimer (ITIMER_REAL, &timer, NULL);
    while (count < 10000)
      f ();
  }
  ```

  ```
  $ powerpc64le-linux-gnu-gcc -O2 -fsplit-stack signal.c
  $ qemu-ppc64le -L /usr/powerpc64le-linux-gnu a.out
  qemu: uncaught target signal 11 (Segmentation fault) - core dumped
  Segmentation fault (core dumped)
  ```

  </details>

- Wrong value of %ebx in the unwinder on i386, fixed by commit [b9c71dfe4fd]

  With -fsplit-stack in 32-bit code, the unwinder can find a wrong value of
  %ebx.  If an exception leaves a signal handler, or a thread is cancelled,
  the program then continues with this value.

  `__morestack` stores %ebx in its frame, and the unwind information names
  this place.  When `__morestack` returns, it stores the return value of
  the function there (libgcc/config/i386/morestack.S).  Then it unblocks
  the signals, so a waiting signal handler starts exactly at this moment.

  All tested versions have this bug (GCC 9.5 to 16.2 and trunk).

  <details>
  <summary>Test program</summary>

  ```c
  /* ebx.c */
  #include <signal.h>
  #include <stdint.h>
  #include <stdio.h>
  #include <sys/time.h>
  #include <unwind.h>

  volatile sig_atomic_t right, wrong;

  __attribute__((noipa)) void
  use (char *p)
  {
  }

  /* Each call needs a new stack segment.  */
  __attribute__((noipa)) void
  f (void)
  {
    char buf[2000000];
    use (buf);
  }

  /* Call f with 42 in %ebx.  */
  __attribute__((noipa)) void
  caller (void)
  {
    int x = 42;
    asm volatile ("call f" : "+b" (x) : : "eax", "ecx", "edx", "memory");
  }

  _Unwind_Reason_Code
  trace (struct _Unwind_Context *context, void *arg)
  {
    int interrupted;
    _Unwind_GetIPInfo (context, &interrupted);
    if (_Unwind_GetRegionStart (context) == (uintptr_t) caller && !interrupted)
      {
        if (_Unwind_GetGR (context, 3) == 42)
          right = right + 1;
        else
          wrong = wrong + 1;
      }
    return _URC_NO_REASON;
  }

  void
  handler (int sig)
  {
    _Unwind_Backtrace (trace, NULL);
  }

  int
  main (void)
  {
    struct itimerval timer = { { 0, 100 }, { 0, 100 } };
    signal (SIGALRM, handler);
    setitimer (ITIMER_REAL, &timer, NULL);
    while (right + wrong < 1000)
      caller ();
    signal (SIGALRM, SIG_IGN);
    printf ("%d right, %d wrong\n", right, wrong);
  }
  ```

  ```
  $ gcc -m32 -O2 -fsplit-stack ebx.c
  $ ./a.out
  528 right, 472 wrong
  ```

  </details>

- Crash of static programs with threads, fixed by commit [898194e079e]

  With -fsplit-stack and -static, a program crashes when it creates a
  thread.

  libgcc then calls functions such as `pthread_key_create`, but it only
  has weak references to them (libgcc/generic-morestack-thread.c).  For
  a weak reference, the linker does not add a function from a static
  library to the program.  If nothing else in the program needs the
  function, libgcc calls a null pointer.

  All tested versions have this bug with glibc 2.35 or later (GCC 9.5 to
  16.2 and trunk).  With glibc 2.31, the test passes.  In that version,
  these functions were not in libc, but in a library of their own.

  <details>
  <summary>Test program</summary>

  ```c
  /* thread.c */
  #include <pthread.h>

  void *
  f (void *p)
  {
    return p;
  }

  int
  main (void)
  {
    pthread_t t;
    pthread_create (&t, NULL, f, NULL);
    return pthread_join (t, NULL);
  }
  ```

  ```
  $ gcc -fsplit-stack -static thread.c
  $ ./a.out
  Segmentation fault (core dumped)
  ```

  </details>

[c563d30ef49]: https://github.com/olk/gcc/commit/c563d30ef4955fe60ccd13f40c2a0d154072ffbc
[b7660453842]: https://github.com/olk/gcc/commit/b7660453842f325e25ea9fe642d2a9a8f8dcb37b
[5eb75994e66]: https://github.com/olk/gcc/commit/5eb75994e66bad4a03a5865682d252c50d718ff0
[e7a029f3489]: https://github.com/olk/gcc/commit/e7a029f348950cb924c0a08f8abead74a1bcc018
[61f5d423731]: https://github.com/olk/gcc/commit/61f5d423731014817bb419efb2cab2847a67b5c3
[6991c2a2270]: https://github.com/olk/gcc/commit/6991c2a22707eb41767c942079c0bbd7a906b2b1
[a112b2072e5]: https://github.com/olk/gcc/commit/a112b2072e53be34ba372149e7cacb876911cc2f
[8f6de667726]: https://github.com/olk/gcc/commit/8f6de667726e025516189d7f338c7cdb0626af60
[c242a7dc4d9]: https://github.com/olk/gcc/commit/c242a7dc4d93e0a81ac0894e856b31949e5fad6c
[6a61d6186d7]: https://github.com/olk/gcc/commit/6a61d6186d758989e95ae8c75870de3be0349cf7
[df648c1f046]: https://github.com/olk/gcc/commit/df648c1f0467ea2df5d55475b2639210a6c00f1c
[3d229c4ce33]: https://github.com/olk/gcc/commit/3d229c4ce335971369729512d5f2df2b84d7039b
[332a9529c4f]: https://github.com/olk/gcc/commit/332a9529c4f828f1fa5c2e3eb59fbe9c9b91a791
[1d7f3f8b5d9]: https://github.com/olk/gcc/commit/1d7f3f8b5d932c90434a3013bc03ff67be93ad67
[2fe76d65aff]: https://github.com/olk/gcc/commit/2fe76d65aff20414c0b27ce3dd66ec9278c2ae2b
[02f8189a84f]: https://github.com/olk/gcc/commit/02f8189a84f4870b30aaf69f6579369d62414eb5
[d9f35ed7eb1]: https://github.com/olk/gcc/commit/d9f35ed7eb143b1632023c3e214a5a264d81a367
[7a89d0206ef]: https://github.com/olk/gcc/commit/7a89d0206efeca084badc095174988d3ac782201
[2787b7cab93]: https://github.com/olk/gcc/commit/2787b7cab93852f3c67b2de0e5c3b18eb083a241
[c84252d9844]: https://github.com/olk/gcc/commit/c84252d984446cf46f4c484efa149780ef81d1bc
[479c8441f42]: https://github.com/olk/gcc/commit/479c8441f420d1b6ac0292db47cf2bbf26baeb9a
[9719a0735fb]: https://github.com/olk/gcc/commit/9719a0735fb4280e0f88ddba65ca5142865e8f17
[898194e079e]: https://github.com/olk/gcc/commit/898194e079e29e304e1753cd484049c295cbe384
[a42470c525e]: https://github.com/olk/gcc/commit/a42470c525eb3daf4f91f96ae1aa0875799c5315
[49161ff007a]: https://github.com/olk/gcc/commit/49161ff007a8c6c6ed87516460dc4f878d1fb28d
[58a768cbb4f]: https://github.com/olk/gcc/commit/58a768cbb4f4855884b8e4a90853fc8fb17ab7bf
[07fc654b3d0]: https://github.com/olk/gcc/commit/07fc654b3d089299ac2acf6b98270f1e16aa3e9d
[d774a226c15]: https://github.com/olk/gcc/commit/d774a226c15a407c237018af6a4e9daea028ed64
[b6a924cf6e7]: https://github.com/olk/gcc/commit/b6a924cf6e7f9b5c0d4644441ea395d3db1f8ec3
[892913a9d81]: https://github.com/olk/gcc/commit/892913a9d8176b22c35e54d966682b58629700b7
[a9a8d961a20]: https://github.com/olk/gcc/commit/a9a8d961a2020fed5ed57fa239854b7a1af1c5f9
[debd4600a20]: https://github.com/olk/gcc/commit/debd4600a2063e340298e4defb5a28287306d3f1
[8638ed98210]: https://github.com/olk/gcc/commit/8638ed982100a6f4123f6bac3203846caa778bfb
[33afced1652]: https://github.com/olk/gcc/commit/33afced1652b15c494fcc57f3f31eab39e5973c0
[06d302355ad]: https://github.com/olk/gcc/commit/06d302355ad09f1442a6d501bfa5b210579e4952
[3f5dd0d0e27]: https://github.com/olk/gcc/commit/3f5dd0d0e278058220fe45c260b3e130e66f6fbc
[0df912e316b]: https://github.com/olk/gcc/commit/0df912e316bb219c9ce9d784960468644f9c43d8
[d05781a7c44]: https://github.com/olk/gcc/commit/d05781a7c44046a319425d3110cb7f71e68a07a4
[b9c71dfe4fd]: https://github.com/olk/gcc/commit/b9c71dfe4fd77deb9c48a5fc60b7b1bcffc9639d
[4cc0f541004]: https://github.com/olk/gcc/commit/4cc0f5410047899ad94f7f22c049995078a8d403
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
