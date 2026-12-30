int main() {
  int a[6] = "hello";
  return 0;
}

// CHECK: str_init_arr_incompatible.c:2:14: error:   int a[6] = "hello";
// CHECK:                                                       ^ array initializer must be an initializer list
