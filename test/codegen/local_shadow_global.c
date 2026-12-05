int a = 1;

int main() {
  __builtin_print(a);
  int a = 2;
  __builtin_print(a);
  return 0;
}
