int main() {
  struct S {
    int x;
  } s = {.x = 2};
  int a = 1;
  &a == &s;
  return 0;
}
