int main() {
  int a[1 - 1];
  return 0;
}

// CHECK: arr_size_non_positive.c:2:11: error:   int a[1 - 1];
// CHECK:                                                ^ size of array must be positive (got 0)
