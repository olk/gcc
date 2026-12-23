/* { dg-do compile { target c++11 } } */
/* { dg-options "-O2" } */
/* { dg-skip-if "" { *-*-* } { "-O0" "-O1" "-Os" } { "" } } */

/* The unwinder passes the address of a landing pad in $26.  The register
   allocator may place insns between the start of the landing pad and the
   computation of the GP, here to spill registers that the asm clobbers.  The
   computation must use the address where it really is.  */

struct transfer { void *c, *d; };
extern void *ctx, *arg;
extern transfer (*fn) (transfer);
[[noreturn]] void die () noexcept;

struct fiber
{
  void *c;
  fiber (void *) { }
};

fiber move (fiber) noexcept;

inline void
resume (fiber f)
{
  f.c ? void () : die ();
  asm ("" : "+r" (arg));
  transfer t;
  fn (t);
}

inline void
body (fiber f)
{
  for (;;)
    try { resume (move (f)); }
    catch (int) { return; }
}

void
entry (transfer t)
try
  {
    asm ("" : "+r" (arg));
    if (__builtin_expect (fn != nullptr, 0))
      fn (t);
    body (t.c);
  }
catch (int)
  {
    transfer (*r) (transfer);
    asm ("" : "+r" (ctx), "+r" (arg), "=r" (r) : :
	 "$1", "$2", "$3", "$4", "$5", "$6", "$7", "$8", "$9", "$10", "$11",
	 "$12", "$13", "$14", "$19", "$20", "$21", "$22", "$23", "$24", "$25",
	 "$26", "$27", "$28");
    if (__builtin_expect (r != nullptr, 0))
      r (t);
  }

/* { dg-final { scan-assembler-not {\t(st|ld[qt]|lda |mov|bis)[^\n]*\n\tldah \$29,0\(\$26\)} } } */
/* { dg-final { scan-assembler {\tldah \$29,0\(\$26\)} } } */
