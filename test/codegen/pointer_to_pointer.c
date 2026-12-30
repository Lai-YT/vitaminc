int printf(char*, ...);

int add_ptr_ptrs(int** x, int** y) {
  return **x + **y;
}

int main(void) {
  int a = 10;
  int* pa = &a;
  int** ppa = &pa;
  printf("%d\n", **ppa);

  int b = 20;
  int* pb = &b;
  *ppa = pb;
  printf("%d\n", **ppa);

  **ppa = 30;
  printf("%d\n", b);
  printf("%d\n", add_ptr_ptrs(&pa, &pb));

  return 0;
}

// CHECK: 10
// CHECK-NEXT: 20
// CHECK-NEXT: 30
// CHECK-NEXT: 60
