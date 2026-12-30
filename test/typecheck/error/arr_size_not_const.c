int main() {
  int n = 3;
  int a[n];
  return 0;
}

// CHECK: arr_size_not_const.c:3:9: error:   int a[n];
// CHECK:                                          ^ array size is not an integer constant expression
