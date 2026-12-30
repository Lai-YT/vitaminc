int foo() {
  return 0;
}

int foo() {
  return 1;
}

// CHECK: func_decl_redefinition.c:5:5: error: int foo() {
// CHECK:                                          ^ redefinition of 'foo'
