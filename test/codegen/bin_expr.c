int printf(char*, ...);

int main(void) {
  int x = 7;
  int y = 6;
  printf("%d\n", 7 % 6 + 5 * 4 - 3 / 2 + 1);
  printf("%d\n", x % y + 5 * 4 - 3 / 2 + 1);
  printf("%d %d %d\n", 5 | 4, 5 ^ 4, 5 & 4);
  printf("%d %d %d\n", x | y, x ^ y, x & y);
  printf("%d %d\n", 1 << 16, -1 << 31);
  printf("%d %d\n", 65536 >> 16, -1 >> 16);
  printf("%d %d %d %d\n", 4 && 3, 0 && 2, 5 || 0, 0 || 0);
  printf("%d %d\n", (x > 0) && (y > 0), (x == 0) || (y == 0));
  return 0;
}

// CHECK: 21
// CHECK-NEXT: 21
// CHECK-NEXT: 5 1 4
// CHECK-NEXT: 7 1 6
// CHECK-NEXT: 65536 -2147483648
// CHECK-NEXT: 1 -1
// CHECK-NEXT: 1 0 1 0
// CHECK-NEXT: 1 0
