int printf(char*, ...);

int *a;

int foo(int a) {
  return a + 1;
}

int main() {
  int a = 2;
  printf("%d\n", foo(a));
  return 0;
}
