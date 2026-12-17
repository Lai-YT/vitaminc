int printf(char*, ...);

int a = 1;

int main() {
  printf("%d\n", a);
  int a = 2;
  printf("%d\n", a);
  return 0;
}
