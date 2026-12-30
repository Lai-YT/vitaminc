int printf(char*, ...);

unsigned g_u = 100 + 200;

unsigned int udiv(unsigned int a, unsigned int b) {
  return a / b;
}

int main() {
  printf("%d\n", sizeof(unsigned int));
  printf("%d\n", g_u);

  int unsigned a = -1;
  unsigned int b = 2;
  int neg = -1;
  int pos = 1;

  // Unsigned vs signed comparisons (usual arithmetic conversion to unsigned).
  printf("%d\n", neg < b);
  printf("%d\n", neg < pos);
  printf("%d\n", a > pos);
  printf("%d\n", b <= a);

  // Unsigned division, modulo, and logical right shift.
  printf("%d\n", a / b);
  printf("%d\n", a % 10);
  printf("%d\n", a >> 1);
  printf("%d\n", udiv(a, 4));

  // Conditional operator with mixed signed/unsigned.
  printf("%d\n", (1 ? neg : b) / 2);

  // Explicit cast.
  printf("%d\n", (unsigned int)-1 >> 2);
  printf("%d\n", (char)300);

  return 0;
}

// CHECK: 4
// CHECK-NEXT: 300
// CHECK-NEXT: 0
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 2147483647
// CHECK-NEXT: 5
// CHECK-NEXT: 2147483647
// CHECK-NEXT: 1073741823
// CHECK-NEXT: 2147483647
// CHECK-NEXT: 1073741823
// CHECK-NEXT: 44
