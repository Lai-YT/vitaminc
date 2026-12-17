int printf(char*, ...);

int main() {
  //
  // switch statement
  //
  switch (3) {
    case 0:
      printf("%d\n", 1);
      break;
    case 3:
      printf("%d\n", 2);
      break;
    default:
      printf("%d\n", 3);
  }
  printf("%d\n", 4);

  //
  // switch statement default in the middle and fall through
  //
  switch (3) {
    case 1:
      printf("%d\n", 5);
      break;
    default:
      printf("%d\n", 6);  // <- Should execute this line.
    case 2:
      printf("%d\n", 7);  // <- And then fall through to this line.
  }
  printf("%d\n", 8);

  //
  // Nested switch statement
  //
  switch (2) {
    case 1:
      switch (1) {
        case 1:
          printf("%d\n", 9);
          break;
        case 2:
          printf("%d\n", 10);
          break;
        default:
          printf("%d\n", 11);
          break;
      }
      printf("%d\n", 12);
      break;
    case 2:
      switch (1) {
        case 1:
          printf("%d\n", 13);  // <- Should execute this line.
          break;
        case 2:
          printf("%d\n", 14);
          break;
        default:
          printf("%d\n", 15);
          break;
      }
      printf("%d\n", 16);
      break;
    default:
      switch (1) {
        case 1:
          printf("%d\n", 17);
          break;
        case 2:
          printf("%d\n", 18);
          break;
        default:
          printf("%d\n", 19);
          break;
      }
      printf("%d\n", 20);
  }
  printf("%d\n", 21);

  return 0;
}
