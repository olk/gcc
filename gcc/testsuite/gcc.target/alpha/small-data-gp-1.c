/* A function that uses the GP to access small data has to set it first, because
   the caller may be in another module.  */
/* { dg-do compile } */
/* { dg-options "-O0 -msmall-data -mexplicit-relocs" } */

int i;
double d;
long l;

int
load_int (void)
{
  return i;
}

void
store_int (int x)
{
  i = x;
}

double
load_double (void)
{
  return d;
}

void
store_double (double x)
{
  d = x;
}

long
atomic (void)
{
  return __atomic_fetch_add (&l, 1, __ATOMIC_SEQ_CST);
}

void
asm_operand (void)
{
  __asm__ ("" : "+m" (i));
}

/* { dg-final { scan-assembler-times {\t\.prologue 1\n} 6 } } */
