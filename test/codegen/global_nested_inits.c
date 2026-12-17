int printf(char*, ...);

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
} t = {{{1}}, {2}, 3};

int a[1][1] = {{1}};

struct S as[2] = {{1, 2}, {3, 4}};

union {
  int x;
  int* p;
} au[2] = {{1, 2}, {3, 4}};

int main() {
  printf("%d\n", t.s.x);
  printf("%d\n", t.s.y);
  printf("%d\n", t.u.x);
  printf("%d\n", t.z);

  printf("%d\n", a[0][0]);

  printf("%d\n", as[0].x);
  printf("%d\n", as[0].y);
  printf("%d\n", as[1].x);
  printf("%d\n", as[1].y);

  printf("%d\n", au[0].x);
  printf("%d\n", au[1].x);
  return 0;
}
