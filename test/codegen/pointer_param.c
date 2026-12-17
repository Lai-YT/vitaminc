int printf(char*, ...);

int add(int* x, int* y) {
  return *x + *y;
}

int main() {
  int a = 3;
  int b = 5;
  printf("%d\n", add(&a, &b));
  return 0;
}
