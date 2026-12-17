int printf(char*, ...);

int main() {
  //
  // if statement
  //
  if (1) {
    printf("%d\n", 1);
  }
  printf("%d\n", 2);

  //
  // if-else statement
  //
  if (1) {
    printf("%d\n", 3);
  } else {
    printf("%d\n", 4);
  }

  //
  // Nested if-else statement
  // Each part is consist of another if-else statement and an if statement.
  //
  if (1) {
    if (1) {
      printf("%d\n", 5);
    } else {
      printf("%d\n", 6);
    }
    if (1) {
      printf("%d\n", 7);
    }
    printf("%d\n", 8);
  } else {
    printf("%d\n", 9);
    if (1) {
      printf("%d\n", 10);
    } else {
      printf("%d\n", 11);
    }
    if (1) {
      printf("%d\n", 12);
    }
    printf("%d\n", 13);
  }
  printf("%d\n", 14);

  return 0;
}
