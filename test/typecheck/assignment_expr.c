struct Pair {
  int x;
  int y;
};

int main() {
  int a;
  int b;
  int c = (a = b = 3 + 2) + 1;
  struct Pair p1 = {1, 2};
  struct Pair p2;
  p2 = p1;
  return a + b + c + p2.x;
}
