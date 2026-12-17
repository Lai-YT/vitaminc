int printf(char*, ...);

int main() {
  int i;
  int j;
  printf("%d\n", i = 0);
  i = (j = 1 + 2 + 3 + 4) + 5;
  printf("%d\n", i);
  printf("%d\n", j);
  return 0;
}
