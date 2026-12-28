int constant_five(void) {
  return 5;
}

int sum3(int a, int b, int c) {
  return a + b + c;
}

int variadic(int a, int b, ...) {
  return a + b;
}

int main() {
  int base = constant_five();
  int total = sum3(base, 2, 3);
  return variadic(total, 4, 5);
}
