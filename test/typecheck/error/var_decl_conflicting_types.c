extern int x;
extern int* x;

// CHECK: var_decl_conflicting_types.c:2:13: error: extern int* x;
// CHECK:                                                       ^ conflicting types for 'x'; was 'int'
