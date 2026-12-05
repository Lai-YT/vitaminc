int *a;

int foo(int a) {
  return a + 1;
}

int main() {
  int a = 2;
  __builtin_print(foo(a));
  return 0;
}
