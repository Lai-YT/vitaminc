int foo(int);
static int foo(int);

// CHECK: func_decl_conflicting_linkage.c:2:12: error: static int foo(int);
// CHECK:                                                         ^ conflicting linkage for 'foo'
