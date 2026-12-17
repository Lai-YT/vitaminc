int printf(char*, ...);

int main() {
  int a = 10;
  int* pa = &a;
  int** ppa = &pa;
  printf("%d\n", **ppa);

  int b = 20;
  int* pb = &b;
  *ppa = pb;
  printf("%d\n", **ppa);

  **ppa = 30;
  printf("%d\n", b);

  return 0;
}
