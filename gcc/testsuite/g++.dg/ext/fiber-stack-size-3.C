// The default size is a multiple of 64 KiB for all targets.
// { dg-do compile { target c++11 } }
// { dg-require-effective-target fiber_switch }
// { dg-skip-if "tests a macro of the option" { *-*-* } { "-fsplit-stack" } { "" } }

static_assert (__GCC_FIBER_STACK_SIZE >= 64 * 1024
	       && __GCC_FIBER_STACK_SIZE % (64 * 1024) == 0, "");
#ifdef __SPLIT_STACK__
# error "defined without -fsplit-stack"
#endif
