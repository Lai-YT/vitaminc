int printf(char*, ...);

union Incomplete;

union Word {
  int full;
  char low_byte;
};

int main(void) {
  union Word w = {4660};
  printf("%d %d\n", w.full, w.low_byte);

  w.low_byte = 86;
  printf("%d %d\n", w.full, w.low_byte);

  union Word* wp = &w;
  wp->full = 42;
  printf("%d %d\n", wp->full, wp->low_byte);

  return 0;
}
