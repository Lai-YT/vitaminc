int printf(char*, ...);

char g_c = 200;
char g_arr[3] = {10, 20, 30};

struct S {
  char a;
  int b;
  char c;
};

char add_char(char a, char b) {
  return a + b;
}

int main() {
  printf("%d\n", sizeof(char));
  printf("%d\n", g_c);
  printf("%d\n", g_arr[0] + g_arr[1] + g_arr[2]);

  char a = 100;
  char b = 100;
  printf("%d\n", a + b);

  char c = 255;
  printf("%d\n", c);
  printf("%d\n", +c);
  printf("%d\n", -c);

  char d = '?';
  char e = '\0';
  printf("%d\n", d);
  printf("%d\n", e);

  char arr[4] = {1, 2, 127, 250};
  char* p = &arr[0];
  printf("%d\n", *p);
  printf("%d\n", *(p + 2));
  printf("%d\n", arr[3]);

  printf("%d\n", ++a);
  printf("%d\n", a++);
  printf("%d\n", a);

  struct S s = {5, 1000, 250};
  printf("%d\n", s.a);
  printf("%d\n", s.b);
  printf("%d\n", s.c);

  printf("%d\n", add_char(60, 70));

  switch (c) {
    case -1:
      printf("%d\n", 42);
      break;
    default:
      printf("%d\n", 0);
      break;
  }

  return 0;
}

// CHECK: 1
// CHECK-NEXT: -56
// CHECK-NEXT: 60
// CHECK-NEXT: 200
// CHECK-NEXT: -1
// CHECK-NEXT: -1
// CHECK-NEXT: 1
// CHECK-NEXT: 63
// CHECK-NEXT: 0
// CHECK-NEXT: 1
// CHECK-NEXT: 127
// CHECK-NEXT: -6
// CHECK-NEXT: 101
// CHECK-NEXT: 101
// CHECK-NEXT: 102
// CHECK-NEXT: 5
// CHECK-NEXT: 1000
// CHECK-NEXT: -6
// CHECK-NEXT: -126
// CHECK-NEXT: 42
