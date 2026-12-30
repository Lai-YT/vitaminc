int x;
static int x;

// CHECK: var_decl_conflicting_linkage.c:2:12: error: static int x;
// CHECK:                                                        ^ conflicting linkage for 'x'
