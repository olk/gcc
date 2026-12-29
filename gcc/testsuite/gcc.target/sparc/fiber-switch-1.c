/* { dg-do compile } */
/* { dg-options "-mflat -fno-split-stack" } */

/* A switch writes register windows to the stack at addresses in %fp, which flat
   functions use for other values.  */

#ifdef __GCC_HAVE_FIBER_SWITCH
# error
#endif
