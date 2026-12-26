int main() {
  int i = 1;
  --i;
  ++i;
  i = +i;
  i = -i;
  i = !i;
  i = ~i;

  // Precedence
  *(int*)&i = 2;

  return 0;
}
