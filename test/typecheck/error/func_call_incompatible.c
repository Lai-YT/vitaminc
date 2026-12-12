int foo(int);

int main() {
  struct S {
    int x;
  } a = {1};
  return foo(a);
}
