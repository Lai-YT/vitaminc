int printf(char*, ...);

enum {
  N = 3,
  M = N + 2,
};

struct S {
  int data[N * 2];
};

int global_arr[M - 1] = {10, 20, 30, 40};

int sum(int a[N], int len) {
  int s = 0;
  for (int i = 0; i < len; ++i) {
    s = s + a[i];
  }
  return s;
}

int main() {
  int a[N] = {1, 2, 3};
  int b[sizeof(int) + 1];
  int mat[N][1 ? 2 : 3] = {{1, 2}, {3, 4}, {5, 6}};
  int (*p)[N] = &a;
  struct S s;

  b[0] = 42;
  b[4] = 99;
  s.data[5] = 77;

  printf("%d\n", sum(a, N));
  printf("%d\n", global_arr[3]);
  printf("%d %d\n", b[0], b[4]);
  printf("%d\n", mat[2][1]);
  printf("%d\n", (*p)[1]);
  printf("%d\n", s.data[5]);
  printf("%u\n", sizeof(int[N]));
  return 0;
}

// CHECK: 6
// CHECK-NEXT: 40
// CHECK-NEXT: 42 99
// CHECK-NEXT: 6
// CHECK-NEXT: 2
// CHECK-NEXT: 77
// CHECK-NEXT: 12
