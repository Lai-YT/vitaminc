int main() {
  struct S {
    int x, y;
  };
  struct U {
    int x;
    int* p;
  };
  struct T {
    struct S s;
    struct U u;
    int z;
  } t = {{{1}, 2}, {4}, 3};
  __builtin_print(t.s.x);
  __builtin_print(t.s.y);
  __builtin_print(t.u.x);
  __builtin_print(t.z);

  int a[1][1] = {{1}};
  __builtin_print(a[0][0]);

  struct S as[2] = {{1, 2}, {3, 4}};
  __builtin_print(as[0].x);
  __builtin_print(as[0].y);
  __builtin_print(as[1].x);
  __builtin_print(as[1].y);

  union {
    int x;
    int* p;
  } au[2] = {{1, 2}, {3, 4}};
  __builtin_print(au[0].x);
  __builtin_print(au[1].x);
  return 0;
}
