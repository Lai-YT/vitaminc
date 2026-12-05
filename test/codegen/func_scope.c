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
  __builtin_print(a);
  __builtin_print(foo());
  __builtin_print(bar());
  return 0;
}
