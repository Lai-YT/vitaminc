int printf(char*, ...);

int classify(int x) {
  int res = 0;
  if (x < 0) {
    res = -1;
  } else if (x == 0) {
    res = 0;
  } else {
    if (x < 10) {
      res = 1;
    } else {
      res = 2;
    }
  }
  return res;
}

int main(void) {
  printf("%d %d %d %d\n", classify(-5), classify(0), classify(5), classify(15));
  return 0;
}

// CHECK: -1 0 1 2
