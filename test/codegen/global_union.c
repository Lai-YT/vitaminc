union U {
  int v;
  int* p;
} u = {.v = 1};

union U uu;

int main() {
  __builtin_print(u.v);

  int a = 1;
  uu.p = &a;
  __builtin_print(*uu.p);
  return 0;
}
