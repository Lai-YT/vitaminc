int main() {
  int a = 1;
  static int b = a;
  return 0;
}

// CHECK: var_decl_block_static_non_const.c:3:18: error:   static int b = a;
// CHECK:                                                                 ^ initializer element is not a compile-time constant
