int foo(void v);

// CHECK: func_decl_void_param.c:1:14: error: int foo(void v);
// CHECK:                                                  ^ argument may not have 'void' type
