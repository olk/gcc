// { dg-do compile { target c++11 } }
// { dg-options "-ffiber-protect-unwind -fdump-tree-gimple" }

// Only the second handler can catch the unwinding of a fiber.

void foo ();

void
bar ()
{
  try { foo (); }
  catch (int) { foo (); }
  catch (...) { foo (); }
}

// { dg-final { scan-tree-dump-times "__cxa_end_catch \\(\\)" 2 "gimple" } }
// { dg-final { scan-tree-dump-times "__gxx_end_catch_unwind \\(" 1 "gimple" } }
