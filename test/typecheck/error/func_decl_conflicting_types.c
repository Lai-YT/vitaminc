int foo(int);
int foo(int, int);

// CHECK: func_decl_conflicting_types.c:2:5: error: int foo(int, int);
// CHECK:                                               ^ conflicting types for 'foo'; was 'int (int)'
