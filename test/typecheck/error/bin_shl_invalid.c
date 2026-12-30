int main() {
  int a = 1;
  int* p = &a;
  a << p;
  return 0;
}

// CHECK: bin_shl_invalid.c:4:5: error:   a << p;
// CHECK:                                   ^ invalid operands to binary expression ('int' and 'int*')
