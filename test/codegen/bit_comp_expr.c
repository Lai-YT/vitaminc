int printf(char*, ...);

int main() {
  // plus 1 and change sign
  printf("%d\n", ~-1);
  printf("%d\n", ~0);
  printf("%d\n", ~1);
  return 0;
}
