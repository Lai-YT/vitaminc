int printf(char*, ...);

unsigned char g_u = 100 + 200;

unsigned char udiv(unsigned char a, unsigned char b) {
  return a / b;
}

int main() {
  printf("%ld\n", sizeof(unsigned char));
  printf("%d\n", g_u);

  char unsigned a = -1;
  unsigned char b = 2;
  char neg = -1;
  char pos = 1;
  printf("%d\n", a);
  printf("%d\n", b);

  // Unsigned vs signed comparisons.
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
  printf("%d\n", (unsigned char)-1 >> 2);
  printf("%d\n", (unsigned char)300);

  return 0;
}

// CHECK: 1
// CHECK-NEXT: 44
// CHECK-NEXT: 255
// CHECK-NEXT: 2
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 127
// CHECK-NEXT: 5
// CHECK-NEXT: 127
// CHECK-NEXT: 63
// CHECK-NEXT: 0
// CHECK-NEXT: 63
// CHECK-NEXT: 44
