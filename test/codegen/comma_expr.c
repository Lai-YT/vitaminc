int printf(char*, ...);

int main() {
  int i;
  int* p;
  printf("%d\n", (i = 3, p = &i, i));
  printf("%d\n", *p);
  return 0;
}

// CHECK: 3
// CHECK-NEXT: 3
