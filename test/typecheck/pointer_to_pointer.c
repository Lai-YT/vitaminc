int main() {
  int a = 10;
  int* pa = &a;
  int** ppa = &pa;

  int b = 20;
  int* pb = &b;
  *ppa = pb;

  **ppa = 30;

  return 0;
}
