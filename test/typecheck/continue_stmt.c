int main() {
  int i = 0;
  int sum = 0;
  do {
    i = i + 1;
    if (i == 2) {
      continue;
    }
    sum = sum + i;
  } while (i < 5);

  return sum;
}
