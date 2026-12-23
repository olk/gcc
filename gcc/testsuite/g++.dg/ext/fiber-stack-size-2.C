// { dg-do compile }
// { dg-options "-ffiber-stack-size=8192" }

int i;

// { dg-error "argument to '-ffiber-stack-size=' is not between 16384 and 1073741824" "" { target *-*-* } 0 }
