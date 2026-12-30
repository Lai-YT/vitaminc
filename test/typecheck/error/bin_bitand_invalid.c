int main() {
  struct S {
    int x;
  } s = {2};
  int a = 1;
  s & a;
  return 0;
}

// CHECK: bin_bitand_invalid.c:6:5: error:   s & a;
// CHECK:                                      ^ invalid operands to binary expression ('struct S' and 'int')
