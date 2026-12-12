struct S {
  int x, y;
} s = {.x = 1 /*, y = 0 */};

struct S us;

int main() {
  __builtin_print(s.x);
  __builtin_print(s.y);

  __builtin_print(us.x);
  __builtin_print(us.y);
  return 0;
}
