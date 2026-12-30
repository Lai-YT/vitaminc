int printf(char*, ...);

int puts(char* s);

char* gp = "global ptr";
char* gp2 = {"global brace ptr"};
char ga[] = "global arr";
char ga_list[] = {"global arr"};
char ga_pad[8] = "abc";
char ga_trunc[3] = "abcdef";
char* g_ptrs[2] = {"one", "two"};
char g_strs[2][4] = {"ab", "cd"};

struct S {
  char* p;
  char a[6];
};

struct S gs = {"g_s_ptr", "g_s"};

int sum_bytes(char* s, int n) {
  int sum = 0;
  for (int i = 0; i < n; ++i) {
    sum = sum + s[i];
  }
  return sum;
}

int strlen(char* s) {
  int l = 0;
  while (*s++ != '\0') {
    ++l;
  }
  return l;
}

int main() {
  // Expression usage & sizeof & subscripting.
  printf("%d\n", sizeof("hello"));
  printf("%d\n", "hello"[1]);
  printf("%d\n", "hello"[5]);
  puts("hello from puts");
  puts("concat " "string");
  // Octal and hexadecimal escape sequeneces are treated verbatim.
  puts("escapes:\t\x41\102\"\\");

  // Local pointer initializers.
  char* lp = "local ptr";
  char* lp2 = {"local brace ptr"};
  puts(lp);
  puts(lp2);

  // Global pointer initializers.
  puts(gp);
  puts(gp2);

  // Local char array initializers.
  char la[] = "local arr";
  printf("%d\n", sizeof(la));
  puts(la);

  char la_brace[] = {"hi"};
  printf("%d\n", sizeof(la_brace));
  puts(la_brace);

  char la_pad[8] = "xyz";
  printf("%d\n", sizeof(la_pad));
  printf("%d\n", sum_bytes(la_pad, 8));

  char la_trunc[3] = "12345";
  printf("%d\n", sizeof(la_trunc));
  printf("%d\n", sum_bytes(la_trunc, 3));

  // Global char array initializers.
  printf("%d\n", sizeof(ga));
  puts(ga);
  puts(ga_list);
  printf("%d\n", sum_bytes(ga_pad, 8));
  printf("%d\n", sum_bytes(ga_trunc, 3));

  // Nested initializers (local & global).
  puts(g_ptrs[0]);
  puts(g_ptrs[1]);
  puts(g_strs[0]);
  puts(g_strs[1]);
  puts(gs.p);
  puts(gs.a);

  struct S ls = {"l_s_ptr", "l_s"};
  puts(ls.p);
  puts(ls.a);

  // Embedded NUL.
  char emb[] = "a\0b";
  printf("%d\n", sizeof(emb));
  printf("%d\n", emb[0]);
  printf("%d\n", emb[1]);
  printf("%d\n", emb[2]);
  printf("%d\n", emb[3]);

  printf("%d\n", strlen("12345"));

  return 0;
}

// CHECK: 6
// CHECK-NEXT: 101
// CHECK-NEXT: 0
// CHECK-NEXT: hello from puts
// CHECK-NEXT: concat string
// CHECK-NEXT: escapes:	x41102"\
// CHECK-NEXT: local ptr
// CHECK-NEXT: local brace ptr
// CHECK-NEXT: global ptr
// CHECK-NEXT: global brace ptr
// CHECK-NEXT: 10
// CHECK-NEXT: local arr
// CHECK-NEXT: 3
// CHECK-NEXT: hi
// CHECK-NEXT: 8
// CHECK-NEXT: 363
// CHECK-NEXT: 3
// CHECK-NEXT: 150
// CHECK-NEXT: 11
// CHECK-NEXT: global arr
// CHECK-NEXT: global arr
// CHECK-NEXT: 294
// CHECK-NEXT: 294
// CHECK-NEXT: one
// CHECK-NEXT: two
// CHECK-NEXT: ab
// CHECK-NEXT: cd
// CHECK-NEXT: g_s_ptr
// CHECK-NEXT: g_s
// CHECK-NEXT: l_s_ptr
// CHECK-NEXT: l_s
// CHECK-NEXT: 4
// CHECK-NEXT: 97
// CHECK-NEXT: 0
// CHECK-NEXT: 98
// CHECK-NEXT: 0
// CHECK-NEXT: 5
