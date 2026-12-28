int main() {
  int x = 10;
  int y = 3;
  int arith = (x + y) * (x - y) / y % 2;
  int bits = (x & y) | (x ^ y) | (1 << 4) | (64 >> 2);
  int logic = (x > 0 && y > 0) || (x == 0);
  return arith + bits + logic;
}
