void f() {
  extern int x;
}
static int x;

// CHECK: var_decl_block_extern_conflict.c:4:12: error: static int x;
// CHECK:                                                          ^ conflicting linkage for 'x'
