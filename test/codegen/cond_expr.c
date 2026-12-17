int printf(char*, ...);

int main() {
  int i = 0;
  int j = 5;
  i = (1 == 2 ? i + 1 : i - 1);
  printf("%d\n", i);
  j = (3 == 3 ? j + 1 : j - 1);
  printf("%d\n", j);
  int* p = &i;
  printf("%d\n", p ? 1 : 0);
  p = &j;
  printf("%d\n", p ? 1 : 0);
  return 0;
}
