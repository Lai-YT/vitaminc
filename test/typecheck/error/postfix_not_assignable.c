int main() {
  int a = 1;
  (a + 1)++;
  return 0;
}

// CHECK: postfix_not_assignable.c:3:6: error:   (a + 1)++;
// CHECK:                                           ^ expression is not assignable
