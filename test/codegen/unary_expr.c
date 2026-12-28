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

  return 0;
}
