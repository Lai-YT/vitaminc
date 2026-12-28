int main() {
  int uninit;
  int init = 0;
  int a, b = 1, c, d = init;
  uninit = d;
  return a + b + c + uninit;
}
