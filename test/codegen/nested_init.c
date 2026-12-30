int printf(char*, ...);

struct S {
  int x;
  int y;
};

union U {
  int a;
  int b;
};

struct T {
  struct S s;
  union U u;
  int arr[2];
};

int main(void) {
  struct T t = {{1, 2}, {3}, {4, 5}};
  printf("%d %d %d %d %d\n", t.s.x, t.s.y, t.u.a, t.arr[0], t.arr[1]);

  int a[2][2] = {{1, 2}, {3, 4}};
  printf("%d %d %d %d\n", a[0][0], a[0][1], a[1][0], a[1][1]);

  struct S as[2] = {{1, 2}, {3, 4}};
  printf("%d %d %d %d\n", as[0].x, as[0].y, as[1].x, as[1].y);

  union U au[2] = {{1}, {3}};
  printf("%d %d\n", au[0].a, au[1].a);

  return 0;
}

// CHECK: 1 2 3 4 5
// CHECK-NEXT: 1 2 3 4
// CHECK-NEXT: 1 2 3 4
// CHECK-NEXT: 1 3
