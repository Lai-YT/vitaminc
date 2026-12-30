int foo() {}

// CHECK: func_decl_no_return.c:1:5: error: int foo() {}
// CHECK:                                       ^ non-void function does not return a value
