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
  __builtin_print(sizeof(char));
  __builtin_print(g_c);
  __builtin_print(g_arr[0] + g_arr[1] + g_arr[2]);

  char a = 100;
  char b = 100;
  __builtin_print(a + b);

  char c = 255;
  __builtin_print(c);
  __builtin_print(+c);
  __builtin_print(-c);

  char d = '?';
  char e = '\0';
  __builtin_print(d);
  __builtin_print(e);

  char arr[4] = {1, 2, 127, 250};
  char* p = &arr[0];
  __builtin_print(*p);
  __builtin_print(*(p + 2));
  __builtin_print(arr[3]);

  __builtin_print(++a);
  __builtin_print(a++);
  __builtin_print(a);

  struct S s = {5, 1000, 250};
  __builtin_print(s.a);
  __builtin_print(s.b);
  __builtin_print(s.c);

  __builtin_print(add_char(60, 70));

  switch (c) {
    case -1:
      __builtin_print(42);
      break;
    default:
      __builtin_print(0);
      break;
  }

  return 0;
}
