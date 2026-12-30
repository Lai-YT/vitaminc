int printf(char*, ...);

struct S {
  int x;
};

int main() {
  int i = 0;
  int j = 5;
  i = (1 == 2 ? i + 1 : i - 1);
  printf("%d\n", i);
  j = (3 == 3 ? j + 1 : j - 1);
  printf("%d\n", j);
  int* p = &i;
  printf("%d\n", p ? 1 : 0);
  p = &j;
  printf("%d\n", p ? 1 : 0);

  struct S s1 = {1};
  struct S s2 = {2};
  printf("%d\n", (1 ? s2 : s1).x);
  return 0;
}

// CHECK: -1
// CHECK-NEXT: 6
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 2
