int main() {
  int a = 1;
  {
    int a = 2;
    __builtin_print(a);
  }
  __builtin_print(a);
  return 0;
}
