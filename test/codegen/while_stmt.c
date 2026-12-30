int printf(char*, ...);

int main() {
  //
  // while statement
  //
  int i = 0;
  while (i > 0) {
    i = i - 1;
  }
  printf("%d\n", i);

  //
  // Nested while statement
  //
  int j = 5;
  while (j > 0) {
    int k = 5;
    while (k > 0) {
      k = k - 1;
    }
    printf("%d\n", k);
    j = j - 1;
  }
  printf("%d\n", j);

  //
  // do-while statement
  //
  int k = 0;
  do {
    k = k + 1;
  } while (k < 5);
  printf("%d\n", k);

  //
  // Nested do-while statement
  //
  int l = 0;
  do {
    int m = 0;
    do {
      m = m + 1;
    } while (m < 5);
    printf("%d\n", m);
    l = l + 1;
  } while (l < 5);
  printf("%d\n", l);
  return 0;
}

// CHECK: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 5
// CHECK-NEXT: 5
// CHECK-NEXT: 5
// CHECK-NEXT: 5
// CHECK-NEXT: 5
// CHECK-NEXT: 5
// CHECK-NEXT: 5
