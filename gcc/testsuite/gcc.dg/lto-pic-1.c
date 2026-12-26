/* Link-time optimization does not generate PIC for a program, not even if its
   objects have been compiled with -fPIC.  The assembler must know about it.  */
/* { dg-do run } */
/* { dg-require-effective-target fpic } */
/* { dg-require-effective-target lto } */
/* { dg-require-linker-plugin "" } */
/* { dg-options "-O2 -fPIC -flto -flto-partition=none -fuse-linker-plugin" } */

int counter = 7;
int *pointer = &counter;

static int __attribute__ ((noipa))
get (void)
{
  return counter;
}

static void __attribute__ ((noipa))
set (int i)
{
  counter = i;
}

int
main (void)
{
  if (get () != 7 || *pointer != 7)
    __builtin_abort ();
  set (8);
  if (get () != 8 || *pointer != 8)
    __builtin_abort ();
  return 0;
}
