int printf(char*, ...);

int main() {
  int i;
  int j;
  printf("%d\n", i = 0);
  i = (j = 1 + 2 + 3 + 4) + 5;
  printf("%d\n", i);
  printf("%d\n", j);

  struct S {
    int x;
    int y;
  };

  struct S s1 = {0, 1};
  struct S s2 = {0, 2};
  printf("%d\n", (s1 = s2).y);

  return 0;
}

// CHECK: 0
// CHECK-NEXT: 15
// CHECK-NEXT: 10
// CHECK-NEXT: 2
