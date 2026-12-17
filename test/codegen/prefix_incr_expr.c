int printf(char*, ...);

int g = 1;
int main() {
  printf("%d\n", ++g);
  printf("%d\n", g);
  int i = 1;
  printf("%d\n", ++i);
  printf("%d\n", i);
  return 0;
}
