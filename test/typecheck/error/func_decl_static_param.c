int foo(static int);

// CHECK: func_decl_static_param.c:1:9: error: int foo(static int);
// CHECK:                                              ^ invalid storage-class specifier in function declarator
