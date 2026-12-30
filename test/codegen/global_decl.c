int printf(char*, ...);

int c;
int d = 6;

int b[2];
int a[3] = {6, 5, 3};
int e[4] = {8, 9};

int main() {
  printf("%d\n", c);
  d = 4;
  printf("%d\n", d);

  printf("%d\n", b[0]);

  a[0] = 7;
  a[2] = 4;
  printf("%d\n", a[0]);
  printf("%d\n", a[1]);
  printf("%d\n", a[2]);

  printf("%d\n", e[0]);
  printf("%d\n", e[1]);
  printf("%d\n", e[2]);
  printf("%d\n", e[3]);
  return 0;
}

// CHECK: 0
// CHECK-NEXT: 4
// CHECK-NEXT: 0
// CHECK-NEXT: 7
// CHECK-NEXT: 5
// CHECK-NEXT: 4
// CHECK-NEXT: 8
// CHECK-NEXT: 9
// CHECK-NEXT: 0
// CHECK-NEXT: 0
