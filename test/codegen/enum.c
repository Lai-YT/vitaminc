int printf(char*, ...);

enum {
  FALSE,
  TRUE,
};

enum E {
  X = 3,
  Y = 4,
};

int main() {
  // Convertible to int.
  int f = TRUE;
  printf("%d\n", f);

  enum Color {
    RED,  // 0
    GREEN = 2,
    BLUE,
  };

  int r = RED;
  enum Color b = GREEN;
  printf("%d\n", r);
  printf("%d\n", b);

  // Enum constants are visible in the scope even if it's declared with a
  // variable.
  enum {
    MONDAY = 1,
    TUESDAY,
    WEDNESDAY = TUESDAY + 1,
    THURSDAY,
    FRIDAY = 5,
    SATURDAY,
    SUNDAY,
  } w = MONDAY;
  int t = TUESDAY;
  printf("%d\n", w);
  printf("%d\n", t);
  printf("%d\n", WEDNESDAY);
  printf("%d\n", THURSDAY);
  printf("%d\n", FRIDAY);
  printf("%d\n", SATURDAY);
  printf("%d\n", SUNDAY);

  enum E u;
  u = X;
  printf("%d\n", u);
  enum E* v;
  v = &u;
  *v = Y;
  printf("%d\n", *v);

  enum F { F = sizeof(enum F*) };
  printf("%d\n", F);

  return 0;
}

// CHECK: 1
// CHECK-NEXT: 0
// CHECK-NEXT: 2
// CHECK-NEXT: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 4
// CHECK-NEXT: 5
// CHECK-NEXT: 6
// CHECK-NEXT: 7
// CHECK-NEXT: 3
// CHECK-NEXT: 4
// CHECK-NEXT: 8
