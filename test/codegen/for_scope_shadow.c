int printf(char*, ...);

int main() {
  int iterations = 0;
  for (int i = 0; i < 3; i = i + 1) {
    for (int i = 0; i < 2; i = i + 1) {
      iterations = iterations + 1;
    }
  }
  printf("%d\n", iterations);
  return 0;
}
