int g = 1;
int main() {
  __builtin_print(++g);
  __builtin_print(g);
  int i = 1;
  __builtin_print(++i);
  __builtin_print(i);
  return 0;
}
