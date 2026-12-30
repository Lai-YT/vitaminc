int main() {
  int a = 1;
  (a + 1) = 2;
  return 0;
}

// CHECK: assign_not_assignable.c:3:6: error:   (a + 1) = 2;
// CHECK:                                          ^ expression is not assignable
