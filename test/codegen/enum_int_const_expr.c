int printf(char*, ...);

enum E {
  BASE = 1,
  NEXT = BASE + 2,

  UADD = (unsigned)NEXT + 1,
  UDIV = (unsigned)UADD / 2,
  UMOD = (unsigned)UDIV % 3,
  USHL = (unsigned)UMOD << 1,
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

  printf("%d %d %d %d\n", UADD, UDIV, UMOD, USHL);
  return 0;
}
