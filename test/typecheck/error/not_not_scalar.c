int main() {
  struct S {
    int x;
  } a;
  return !(a);
}

// CHECK: not_not_scalar.c:5:12: error:   return !(a);
// CHECK:                                          ^ invalid argument type 'struct S' to unary expression
