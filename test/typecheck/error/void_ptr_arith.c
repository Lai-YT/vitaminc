int main() {
  int x = 1;
  void* p = &x;
  void* q = p + 1;
  return 0;
}

// CHECK: void_ptr_arith.c:4:15: error:   void* q = p + 1;
// CHECK:                                             ^ invalid operands to binary expression ('void*' and 'int')
