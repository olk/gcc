// { dg-do compile { target c++11 } }
// { dg-options "-ffiber-stack-size=1MiB" }
// { dg-require-effective-target fiber_switch }

static_assert (__GCC_FIBER_STACK_SIZE == 1024 * 1024, "");
