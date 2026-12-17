int printf(char*, ...);

union U {
  int v;
  int* p;
} u = {1};

union U uu;

int main() {
  printf("%d\n", u.v);

  int a = 1;
  uu.p = &a;
  printf("%d\n", *uu.p);
  return 0;
}
