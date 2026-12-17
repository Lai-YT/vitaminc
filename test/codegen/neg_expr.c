int printf(char*, ...);

int main() {
  printf("%d\n", -1);
  printf("%d\n", -0);
  printf("%d\n", -(-1));
  return 0;
}
