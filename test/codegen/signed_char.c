int printf(char*, ...);

signed char g_s = 100 + 28;

signed char sdiv(signed char a, signed char b) {
  return a / b;
}

int main() {
  // CHECK: 1
  printf("%ld\n", sizeof(signed char));
  // CHECK-NEXT: -128
  printf("%d\n", g_s);

  signed char a = -1;
  signed char b = 2;
  unsigned char u = 1;
  char pos = 1;
  // CHECK-NEXT: -1
  printf("%d\n", a);
  // CHECK-NEXT: 2
  printf("%d\n", b);

  // Signed vs unsigned comparisons.
  // CHECK-NEXT: 1
  printf("%d\n", a < u);
  // CHECK-NEXT: 1
  printf("%d\n", a < pos);
  // CHECK-NEXT: 1
  printf("%d\n", b > pos);
  // CHECK-NEXT: 1
  printf("%d\n", a <= b);

  // Signed division, modulo, and right shift.
  // CHECK-NEXT: 0
  printf("%d\n", a / b);
  // CHECK-NEXT: -1
  printf("%d\n", a % b);
  // CHECK-NEXT: -1
  printf("%d\n", a >> 1);
  // CHECK-NEXT: -3
  printf("%d\n", sdiv(-7, 2));

  // Conditional operator with mixed signed/unsigned.
  // CHECK-NEXT: 0
  printf("%d\n", (1 ? a : u) / 2);

  // Explicit cast.
  // CHECK-NEXT: -1
  printf("%d\n", (signed char)255);
  // CHECK-NEXT: -126
  printf("%d\n", (signed char)130);

  return 0;
}
