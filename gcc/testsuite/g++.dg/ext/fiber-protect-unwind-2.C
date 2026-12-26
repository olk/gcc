// { dg-do compile { target c++11 } }
// { dg-options "-fno-fiber-protect-unwind -fdump-tree-gimple" }

// Without -ffiber-protect-unwind, the program does not need the function.

void foo ();

void
bar ()
{
  try { foo (); }
  catch (...) { foo (); }
}

// { dg-final { scan-tree-dump-times "__cxa_end_catch \\(\\)" 1 "gimple" } }
// { dg-final { scan-tree-dump-not "__gxx_end_catch_unwind" "gimple" } }
