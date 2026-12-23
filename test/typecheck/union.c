int main() {
  // forward declaration
  union u;

  union shape {
    int square;
    int circle;
    int triangle;
  };

  union /* unnamed */ {
    int a;
    int b;
    int c;
    int d;
    int e;
  } u;

  // It's a legal case, but compilers like GCC may show warning of excessing elements.
  // The value of the members is 3.
  union shape s = {3, 4, 5};
  // Three members in circle variable share the same memory location, so every member is 1.
  union shape circle = {1};

  union shape a, *b, c[3];

  s.circle;

  union birth_place {
    int tw;
    int us;
  } yt = {1};

  return 0;
}
