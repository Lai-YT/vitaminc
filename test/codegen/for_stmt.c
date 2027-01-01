int printf(char*, ...);

int main() {
  //
  // for loop
  //
  int j = 0;
  for (int i = 0; i < 5; i = i + 1) {
    j = j + 1;
  }
  // CHECK: 5
  printf("%d\n", j);

  int i = 0;
  for (; i < 5;) {
    j = j + 1;
    i = i + 1;
  }
  // CHECK-NEXT: 10
  printf("%d\n", j);

  //
  // Nested for loop
  //
  int k = 0;
  for (int i = 0, e = 5; i < e; i = i + 1) {
    for (int j = 0; j < 5; j = j + 1) {
      k = k + 1;
    }
  }
  // CHECK-NEXT: 25
  printf("%d\n", k);
  return 0;
}
