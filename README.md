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

- The program can provide the stack as a std::span<std::byte>, with a
  function that releases it after the fiber has ended.

- With -fsplit-stack, the stacks from the library grow when they are
  too small, but those from the program do not.  This is available on
  GNU/Linux for x86, 64-bit PowerPC and S/390.

- As an extension, std::experimental::unwind() ends a suspended fiber
  early and destroys the objects on its stack.

For details, see "Fibers" in the libstdc++ manual, in the file
libstdc++-v3/doc/xml/manual/using.xml.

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
