int foo(int);

int main() {
  struct S {
    int x;
  } a = {.x = 1};
  return foo(a);
}
