int printf(char*, ...);

struct S {
  int x, y;
} s = {1 /*, 0 */};

struct S us;

int main() {
  printf("%d\n", s.x);
  printf("%d\n", s.y);

  printf("%d\n", us.x);
  printf("%d\n", us.y);
  return 0;
}
