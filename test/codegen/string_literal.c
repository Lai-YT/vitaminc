int puts(char* s);

char* gp = "global ptr";
char* gp2 = {"global brace ptr"};
char ga[] = "global arr";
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
  __builtin_print(sizeof("hello"));
  __builtin_print("hello"[1]);
  __builtin_print("hello"[5]);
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
  __builtin_print(sizeof(la));
  puts(la);

  char la_brace[] = {"hi"};
  __builtin_print(sizeof(la_brace));
  puts(la_brace);

  char la_pad[8] = "xyz";
  __builtin_print(sizeof(la_pad));
  __builtin_print(sum_bytes(la_pad, 8));

  char la_trunc[3] = "12345";
  __builtin_print(sizeof(la_trunc));
  __builtin_print(sum_bytes(la_trunc, 3));

  // Global char array initializers.
  __builtin_print(sizeof(ga));
  puts(ga);
  __builtin_print(sum_bytes(ga_pad, 8));
  __builtin_print(sum_bytes(ga_trunc, 3));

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
  __builtin_print(sizeof(emb));
  __builtin_print(emb[0]);
  __builtin_print(emb[1]);
  __builtin_print(emb[2]);
  __builtin_print(emb[3]);

  __builtin_print(strlen("12345"));

  return 0;
}
