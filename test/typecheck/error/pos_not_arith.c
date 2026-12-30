int main() {
  int a = 1;
  return +(&a);
}

// CHECK: pos_not_arith.c:3:12: error:   return +(&a);
// CHECK:                                         ^ invalid argument type 'int*' to unary expression
