int printf(char*, ...);

int main() {
  int a = 1;
  {
    int a = 2;
    printf("%d\n", a);
  }
  printf("%d\n", a);
  return 0;
}
