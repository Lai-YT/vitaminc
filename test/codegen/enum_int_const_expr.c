int printf(char*, ...);

enum E {
  BASE = 1,
  NEXT = BASE + 2,
};

int global_value = NEXT;

int main() {
  printf("%d\n", global_value);

  switch (NEXT) {
    case BASE + 2:
      printf("%d\n", 4);
      break;
    default:
      break;
  }
  return 0;
}
