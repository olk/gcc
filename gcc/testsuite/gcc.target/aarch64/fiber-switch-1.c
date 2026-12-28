/* { dg-do compile { target fiber_switch } } */
/* { dg-options "-O2 -mbranch-protection=none -mharden-sls=none" } */
/* { dg-final { check-function-bodies "**" "" "" } } */

/*
** switch_fiber:
**	...
**	bl	_*__arm_za_disable
**	adr	x16, (\.?[A-Z0-9]+)
**	mov	x17, sp
**	stp	x17, x29, \[x2\]
**	str	x16, \[x2, 16\]
**	ldp	x17, x29, \[x0\]
**	ldr	x16, \[x0, 16\]
**	mov	x30, 0
**	mov	sp, x17
**	br	x16
**	mov	x0, x1
**	...
*/
void *
switch_fiber (void *from, void *to, void *value)
{
  return __builtin_fiber_switch (from, to, value);
}

/*
** init_fiber:
**	stp	x1, xzr, \[x0\]
**	str	x2, \[x0, 16\]
**	ret
*/
void
init_fiber (void *state, void *top, void (*entry) (void *, void *))
{
  __builtin_fiber_init (state, top, entry);
}

/* The fiber continues behind the jump.  */
/* { dg-final { scan-assembler {\tadr\tx16, (\.?L[0-9]+)\n.*\tbr\tx16\n\1:\n} } } */

/* All call-saved registers are saved, as the switch preserves none.  */
/* { dg-final { scan-assembler {stp\tx27, x28, \[sp} } } */
/* { dg-final { scan-assembler {stp\td14, d15, \[sp} } } */
