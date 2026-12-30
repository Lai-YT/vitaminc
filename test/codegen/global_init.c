int printf(char*, ...);

struct S {
  int x;
  int y;
};

union U {
  int a;
  int b;
};

union PtrOrInt {
  int a;
  int* p;
};

struct T {
  struct S s;
  union U u;
  int arr[2];
};

struct S g_partial = {1};
struct S g_zero;
union PtrOrInt g_u_init = {42};
union PtrOrInt g_u_zero;

struct T t = {{1, 2}, {3}, {4, 5}};
int a[2][2] = {{1, 2}, {3, 4}};
struct S as[2] = {{1, 2}, {3, 4}};
union U au[2] = {{1}, {3}};

int main(void) {
  printf("%d %d %d %d\n", g_partial.x, g_partial.y, g_zero.x, g_zero.y);

  int local_val = 99;
  g_u_zero.p = &local_val;
  printf("%d %d\n", g_u_init.a, *g_u_zero.p);

  printf("%d %d %d %d %d\n", t.s.x, t.s.y, t.u.a, t.arr[0], t.arr[1]);
  printf("%d %d %d %d\n", a[0][0], a[0][1], a[1][0], a[1][1]);
  printf("%d %d %d %d\n", as[0].x, as[0].y, as[1].x, as[1].y);
  printf("%d %d\n", au[0].a, au[1].a);

  return 0;
}

// CHECK: 1 0 0 0
// CHECK-NEXT: 42 99
// CHECK-NEXT: 1 2 3 4 5
// CHECK-NEXT: 1 2 3 4
// CHECK-NEXT: 1 2 3 4
// CHECK-NEXT: 1 3
