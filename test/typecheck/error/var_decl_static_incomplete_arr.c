static int a[];

// CHECK: var_decl_static_incomplete_arr.c:1:12: error: static int a[];
// CHECK:                                                          ^ array size missing in 'a'
