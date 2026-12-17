int printf(char*, ...);

int a = 3;

int foo() {
  int a = 1;
  return a;
}

int bar() {
  int b = 2;
  int* a = &b;
  return *a;
}

int main() {
  printf("%d\n", a);
  printf("%d\n", foo());
  printf("%d\n", bar());
  return 0;
}
