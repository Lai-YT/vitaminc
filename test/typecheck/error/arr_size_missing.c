int main() {
  int a[];
  return 0;
}

// CHECK: arr_size_missing.c:2:7: error:   int a[];
// CHECK:                                      ^ array size missing in 'a'
