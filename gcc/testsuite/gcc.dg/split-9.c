/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-fsplit-stack" } */

#if __SPLIT_STACK__ != 1
# error "__SPLIT_STACK__ is not defined"
#endif
int i;
