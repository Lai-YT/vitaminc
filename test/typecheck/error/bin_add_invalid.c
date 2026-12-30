int main() {
  int a = 1;
  int* p = &a;
  p + p;
  return 0;
}

// CHECK: bin_add_invalid.c:4:5: error:   p + p;
// CHECK:                                   ^ invalid operands to binary expression ('int*' and 'int*')
