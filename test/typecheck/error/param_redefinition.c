int foo(int a, int a);

// CHECK: param_redefinition.c:1:20: error: int foo(int a, int a);
// CHECK:                                                      ^ redefinition of parameter 'a'
