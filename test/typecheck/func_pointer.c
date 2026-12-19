int add(int a, int b) {
  return a + b;
}

int main() {
  int (*p)(int, int);
  p = add;
  int c = p(2, 3);
  p = &add;
  int d = (*p)(1, 2);

  // Array to function pointers.
  int (*ap[4])(int, int);
  ap[0] = add;

  return 0;
}
