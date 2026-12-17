int printf(char*, ...);

int main() {
  printf("%d\n", 7 % 6 + 5 * 4 - 3 / 2 + 1);
  printf("%d\n", 5 | 4);
  printf("%d\n", 5 ^ 4);
  printf("%d\n", 5 & 4);
  printf("%d\n", 1 << 16);
  printf("%d\n", -1 << 31);
  printf("%d\n", 65536 >> 16);
  printf("%d\n", -1 >> 16);
  printf("%d\n", 4 && 3);
  printf("%d\n", 0 && 2);
  printf("%d\n", 5 || 0);
  printf("%d\n", 0 || 0);
  printf("%d\n", (1, 2));
  return 0;
}
