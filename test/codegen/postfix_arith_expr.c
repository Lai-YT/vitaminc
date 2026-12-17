int printf(char*, ...);

int main() {
  int a = 0;

  printf("%d\n", a++);
  printf("%d\n", a--);

  int b = a++;
  printf("%d\n", b++);

  return 0;
}
