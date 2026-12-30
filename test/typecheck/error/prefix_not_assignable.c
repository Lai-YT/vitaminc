int main() {
  int a = 1;
  ++(a + 1);
  return 0;
}

// CHECK: prefix_not_assignable.c:3:8: error:   ++(a + 1);
// CHECK:                                            ^ expression is not assignable
