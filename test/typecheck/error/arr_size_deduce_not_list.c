int main() {
  int arr[] = 1;
  return 0;
}

// CHECK: arr_size_deduce_not_list.c:2:15: error:   int arr[] = 1;
// CHECK:                                                       ^ array initializer must be an initializer list
