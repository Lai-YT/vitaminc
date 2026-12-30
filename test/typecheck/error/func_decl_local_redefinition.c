int main() {
  int foo = 0;
  int foo();
  return 0;
}

// CHECK: func_decl_local_redefinition.c:3:7: error:   int foo();
// CHECK:                                                  ^ redefinition of 'foo' as different kind of symbol
