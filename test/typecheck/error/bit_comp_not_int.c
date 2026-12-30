int main() {
  int a = 1;
  return ~(&a);
}

// CHECK: bit_comp_not_int.c:3:12: error:   return ~(&a);
// CHECK:                                            ^ invalid argument type 'int*' to unary expression
