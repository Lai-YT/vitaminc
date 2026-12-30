int main() {
  void x;
  return 0;
}

// CHECK: var_decl_void.c:2:8: error:   void x;
// CHECK:                                    ^ variable has incomplete type 'void'
