int printf(char*, ...);

int global_arr[2] = {1, 2};

int main() {
  // NOTE: Local scope array should not be 0-initialized, and the generated IR has to be checked manually.
  int a[4];

  a[0] = 1;
  printf("%d\n", a[0]);

  a[1] = 2;
  a[2] = a[1];
  printf("%d\n", a[2]);

  a[3] = 2 + a[2];
  printf("%d\n", a[3]);

  int b = 2, c = 0, d[4] = {1, b, c = 3, 4};
  printf("%d\n", d[0]);
  printf("%d\n", d[1]);
  printf("%d\n", d[2]);
  printf("%d\n", d[3]);

  int e[3] = {1};
  printf("%d\n", e[0]);
  printf("%d\n", e[1]);
  printf("%d\n", e[2]);

  global_arr[1] = 3;
  printf("%d\n", global_arr[0]);
  printf("%d\n", global_arr[1]);
  return 0;
}

// CHECK: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 4
// CHECK-NEXT: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 4
// CHECK-NEXT: 1
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 1
// CHECK-NEXT: 3
