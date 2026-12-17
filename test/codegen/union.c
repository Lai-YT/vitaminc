int printf(char*, ...);

int main() {
  union u;

  union shape {
    int square;
    int circle;
    int triangle;
  };

  // It's a legal case, but compilers like GCC may show warning of excessing elements.
  // The value of the members is 3.
  union shape s = {3, 4, 5};

  // Every member shares the same starting memory address, so their value are the same.
  printf("%d\n", s.square);
  printf("%d\n", s.circle);
  printf("%d\n", s.triangle);

  s.circle = 4;
  printf("%d\n", s.square);
  printf("%d\n", s.circle);
  printf("%d\n", s.triangle);

  union birth_place {
    int tw;
    int us;
  } yt = {1};

  printf("%d\n", yt.tw);

  return 0;
}
