int main() {
  int i = 0;
  int j = 5;
  i = (1 == 2 ? i + 1 : i - 1);
  __builtin_print(i);
  j = (3 == 3 ? j + 1 : j - 1);
  __builtin_print(j);
  int* p = &i;
  __builtin_print(p ? 1 : 0);
  p = &j;
  __builtin_print(p ? 1 : 0);
  return 0;
}
