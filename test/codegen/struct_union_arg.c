int printf(char*, ...);

struct Small {
  char a;
  char b;
  char c;
};

struct Medium {
  int a;
  int b;
  int c;
};

struct Large {
  int arr[6];
};

union Mix {
  struct Small s;
  int x;
};

int fwd_small(struct Small s);

int sum_small(struct Small s) {
  return s.a + s.b + s.c;
}

int sum_medium(struct Medium m) {
  return m.a + m.b + m.c;
}

int sum_large(struct Large l) {
  int total = 0;
  for (int i = 0; i < 6; ++i) {
    total = total + l.arr[i];
  }
  return total;
}

int mutate_medium(struct Medium m) {
  m.a = 100;
  m.b = 200;
  return m.a + m.b + m.c;
}

int mutate_large(struct Large l) {
  for (int i = 0; i < 6; ++i) {
    ++l.arr[i];
  }
  int total = 0;
  for (int i = 0; i < 6; ++i) {
    total = total + l.arr[i];
  }
  return total;
}

int read_mix(union Mix u) {
  return u.x;
}

int mix_args(char c, unsigned char uc, struct Small s, int k) {
  return c + uc + s.a + s.b + s.c + k;
}

int main(void) {
  struct Small s = {1, 2, 3};
  printf("%d\n", sum_small(s));
  printf("%d\n", fwd_small(s));

  struct Medium m1 = {10, 20, 30};
  struct Medium m2 = {1, 2, 3};
  printf("%d\n", sum_medium(m1));
  printf("%d\n", mutate_medium(m1));
  printf("%d\n", sum_medium(m1));

  int (*fp)(struct Medium) = sum_medium;
  printf("%d\n", fp(m1));
  printf("%d\n", fp(1 ? m2 : m1));
  printf("%d\n", fp(m2 = m1));
  printf("%d\n", sum_medium(m2));

  struct Large l = {{1, 2, 3, 4, 5, 6}};
  printf("%d\n", sum_large(l));
  printf("%d\n", mutate_large(l));
  printf("%d\n", sum_large(l));

  union Mix u;
  u.x = 42;
  printf("%d\n", read_mix(u));

  printf("%d\n", mix_args(1, 200, s, 5));
  return 0;
}

int fwd_small(struct Small s) {
  return s.a * 100 + s.b * 10 + s.c;
}

// CHECK: 6
// CHECK-NEXT: 123
// CHECK-NEXT: 60
// CHECK-NEXT: 330
// CHECK-NEXT: 60
// CHECK-NEXT: 60
// CHECK-NEXT: 6
// CHECK-NEXT: 60
// CHECK-NEXT: 60
// CHECK-NEXT: 21
// CHECK-NEXT: 27
// CHECK-NEXT: 21
// CHECK-NEXT: 42
// CHECK-NEXT: 212
