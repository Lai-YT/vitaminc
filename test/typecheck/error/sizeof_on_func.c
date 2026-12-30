int main() {
  int a = sizeof(main);
  return 0;
}

// CHECK: sizeof_on_func.c:2:18: error:   int a = sizeof(main);
// CHECK:                                                ^ invalid application of 'sizeof' to a function type
