struct S {
  int x;
};

int main() {
  struct S s = {1};
  int a = (int)s;
  return 0;
}

// CHECK: cast_not_scalar.c:7:11: error:   int a = (int)s;
// CHECK:                                          ^ operand of type 'struct S' where scalar type is required
