int main() {
  struct S {
    int x;
  } s = {2};
  int a = 1;
  &a == &s;
  return 0;
}

// CHECK: bin_eq_invalid.c:6:6: error:   &a == &s;
// CHECK:                                   ^ invalid operands to binary expression ('int*' and 'struct S*')
