int printf(char*, ...);

int *global_ptr;

int add_ptrs(int* x, int* y) {
  return *x + *y;
}

int main(void) {
  int a = 10;
  int *b = &a, *c;
  printf("%d\n", a);

  *b = 5;
  printf("%d %d\n", a, *b);

  c = b;
  *c = 4;
  printf("%d %d\n", a, *c);

  int* d = c;
  *d = 3;
  printf("%d %d\n", a, *d);

  int x = 1;
  int y = 2;
  printf("%d\n", *&x + *&y);
  printf("%d\n", add_ptrs(&x, &y));

  global_ptr = &x;
  printf("%d\n", *global_ptr);
  *global_ptr = 3;
  printf("%d\n", *global_ptr);

  return 0;
}

// CHECK: 10
// CHECK-NEXT: 5 5
// CHECK-NEXT: 4 4
// CHECK-NEXT: 3 3
// CHECK-NEXT: 3
// CHECK-NEXT: 3
// CHECK-NEXT: 1
// CHECK-NEXT: 3
