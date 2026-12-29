/* The landing pad of a function is in front of its stack check.  The function
   changes the shadow stack only after the check, because it can continue
   with the return address of __morestack.  In the large code model, the
   address of __morestack is in the constant pool.  */
/* { dg-do compile { target rv64 } } */
/* { dg-require-effective-target split_stack } */
/* { dg-options "-O2 -march=rv64gc_zicfilp_zicfiss -mabi=lp64d -fcf-protection=full -mcmodel=large -fno-pie -fsplit-stack -fno-rename-registers" } */

void use (void *);

int
f (int i)
{
  char buf[100];

  use (buf);
  return i;
}

/* { dg-final { scan-assembler {\nf:\n(?:\t?\..*\n)*\tlpad\t0\n\tld\tt1,-8\(tp\)\n\tb(?:ltu|geu)\tsp,t1,.*\n(?:\t?\..*\n)*\tsspush\tra\n} } } */
/* { dg-final { scan-assembler {\tld\tt0,\.LC[0-9]+\n(?:\t(?:addi|li)\t.*\n)*\tjalr\tt0,t0\n} } } */
/* { dg-final { scan-assembler {\n\.LC[0-9]+:\n\t\.dword\t__morestack\n} } } */
