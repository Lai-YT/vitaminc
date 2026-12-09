int main() {
  struct S {
    int x;
  } s = {.x = 2};
  int a = 1;
  s & a;
  return 0;
}
