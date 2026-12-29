/* With these code models, __morestack can be too far away for a B instruction.
   The linker can make the jump shorter, so the address behind it must be a
   label.  */
/* { dg-do compile } */
/* { dg-require-effective-target split_stack } */
/* { dg-require-effective-target loongarch_call36_support } */
/* { dg-options "-O2 -mexplicit-relocs=always -fsplit-stack" } */
/* { dg-additional-options "-mcmodel=extreme -fno-plt -ffat-lto-objects" } */

void use (void *);

int
f (int i)
{
  char buf[100];

  use (buf);
  return i;
}

int __attribute__ ((target ("cmodel=medium")))
g (int i)
{
  char buf[100];

  use (buf);
  return i;
}

/* { dg-final { scan-assembler-times {\tpcaddi\t\$r18,%pcrel_20\((\.L[0-9]+)\)\n\tpcaddu18i\t\$r12,%call36\(__morestack\)\n\tjirl\t\$r0,\$r12,0\n\1:} 2 } } */
