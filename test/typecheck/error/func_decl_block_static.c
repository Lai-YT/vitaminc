int main() {
  static int foo();
  return foo();
}

// CHECK: func_decl_block_static.c:2:14: error:   static int foo();
// CHECK:                                                    ^ function declared in block scope cannot have explicit storage class other than 'extern'
