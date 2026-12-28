int main() {
  int sum = 0;
  int i;
  for (i = 0; i < 5; i = i + 1) {
    sum = sum + i;
  }
  for (int a = 0, b = 5; a < b; a = a + 1) {
    sum = sum + a;
  }
  for (;;) {
    break;
  }

  return sum;
}
