int printf(char*, ...);

int x = 10;
int *p;

int shadow_with_param(int p) {
  return p + 1;
}

int local_in_func(void) {
  int x = 1;
  return x;
}

int ptr_shadow_in_func(void) {
  int b = 2;
  int* x = &b;
  return *x;
}

int main(void) {
  // Global vs local shadowing
  printf("%d\n", x);
  {
    int x = 20;
    printf("%d\n", x);
    {
      int x = 30;
      printf("%d\n", x);
    }
    printf("%d\n", x);
  }
  printf("%d\n", x);

  // Function scope and parameter shadowing global pointer
  printf("%d %d %d\n", local_in_func(), ptr_shadow_in_func(), shadow_with_param(4));

  // Nested for-loop variable shadowing
  int iterations = 0;
  for (int i = 0; i < 3; i = i + 1) {
    for (int i = 0; i < 2; i = i + 1) {
      iterations = iterations + 1;
    }
  }
  printf("%d\n", iterations);

  return 0;
}

// CHECK: 10
// CHECK-NEXT: 20
// CHECK-NEXT: 30
// CHECK-NEXT: 20
// CHECK-NEXT: 10
// CHECK-NEXT: 1 2 5
// CHECK-NEXT: 6
