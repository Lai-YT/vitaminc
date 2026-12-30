int main() {
  int a = 1;
  int* p = &(a++);
  return 0;
}

// CHECK: addr_not_lvalue.c:3:14: error:   int* p = &(a++);
// CHECK:                                             ^ taking address requires lvalue operand
