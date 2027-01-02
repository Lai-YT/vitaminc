int printf(char*, ...);

int main(void) {
  int pos = 5;
  int neg = -5;
  int zero = 0;

  printf("%d %d %d\n", +1, +0, +(-1));
  printf("%d %d %d\n", +pos, +zero, +neg);

  printf("%d %d %d\n", -1, -0, -(-1));
  printf("%d %d %d\n", -pos, -zero, -neg);

  printf("%d %d %d\n", !1, !2, !0);
  printf("%d %d %d\n", !pos, !zero, !neg);

  printf("%d %d %d\n", ~-1, ~0, ~1);
  printf("%d %d %d\n", ~pos, ~zero, ~neg);

  printf("%d\n", -4294967295U);

  return 0;
}

// CHECK: 1 0 -1
// CHECK-NEXT: 5 0 -5
// CHECK-NEXT: -1 0 1
// CHECK-NEXT: -5 0 5
// CHECK-NEXT: 0 0 1
// CHECK-NEXT: 0 1 0
// CHECK-NEXT: 0 -1 -2
// CHECK-NEXT: -6 -1 4
// CHECK-NEXT: 1
