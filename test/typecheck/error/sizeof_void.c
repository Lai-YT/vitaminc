int main() {
  int s = sizeof(void);
  return 0;
}

// CHECK: sizeof_void.c:2:11: error:   int s = sizeof(void);
// CHECK:                                      ^ invalid application of 'sizeof' to an incomplete type 'void'
