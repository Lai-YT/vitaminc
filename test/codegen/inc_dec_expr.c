int printf(char*, ...);

int g = 1;

int main(void) {
  printf("%d %d\n", ++g, g);
  printf("%d %d\n", --g, g);

  int i = 2;
  printf("%d %d\n", ++i, i);
  printf("%d %d\n", --i, i);

  int a = 0;
  printf("%d\n", a++);
  printf("%d\n", a--);
  int b = a++;
  printf("%d %d\n", b++, a);

  return 0;
}
