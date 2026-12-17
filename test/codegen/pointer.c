int printf(char*, ...);

int *global_ptr;

int main() {
  int a = 10;
  int *b = &a, *c;
  printf("%d\n", a);

  *b = 5;
  printf("%d\n", a);
  printf("%d\n", *b);

  c = b;
  *c = 4;
  printf("%d\n", a);
  printf("%d\n", *c);

  int* d = c;
  *d = 3;
  printf("%d\n", a);
  printf("%d\n", *d);

  int x = 1;
  int y = 2;
  int z = *&x + *&y;
  printf("%d\n", z);

  global_ptr = &x;
  printf("%d\n", *global_ptr);
  *global_ptr = 3;
  printf("%d\n", *global_ptr);

  return 0;
}
