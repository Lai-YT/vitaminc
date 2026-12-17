int printf(char*, ...);

int main() {
  goto first;
second:
  printf("%d\n", 2);
  goto third;
first:
  printf("%d\n", 1);
  goto second;
third:
  printf("%d\n", 3);

  return 0;
}
