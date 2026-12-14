int main() {
  struct S {
    int x, y;
  };
  struct T {
    struct S s;
    int z;
  } t = {{{1}, 2}, 3};
  int a[1][1] = {{1}};
  struct S as[2] = {{1, 2}, {3, 4}};
  union {
    int x;
    int* p;
  } au[2] = {{1, 2}, {3, 4}};
  return 0;
}
