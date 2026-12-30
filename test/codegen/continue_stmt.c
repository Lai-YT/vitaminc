int printf(char*, ...);

int main() {
  int i = 0;
  int x = 0;

  //
  // continue statement in un-nested loops
  //
  i = 0;
  x = 0;
  while (i < 10) {
    i = i + 1;
    if (i > 3) {
      continue;
    }
    x = x + 1;
  }
  printf("%d\n", x);

  i = 0;
  x = 0;
  do {
    i = i + 1;
    if (i > 5) {
      continue;
    }
    x = x + 1;
  } while (i < 10);
  printf("%d\n", x);

  i = 0;
  x = 0;
  for (; i < 10; i = i + 1) {
    if (i >= 7) {
      continue;
    }
    x = x + 1;
  }
  printf("%d\n", x);

  //
  // continue statement in nested loops
  //
  i = 0;
  x = 0;
  while (i < 10) {
    int j = 0;
    while (j < 10) {
      j = j + 1;
      if (j > 3) {
        continue;
      }
      x = x + 1;
    }
    i = i + 1;
  }
  printf("%d\n", x);

  i = 0;
  x = 0;
  do {
    int j = 0;
    do {
      j = j + 1;
      if (j > 5) {
        continue;
      }
      x = x + 1;
    } while (j < 10);
    i = i + 1;
  } while (i < 10);
  printf("%d\n", x);

  i = 0;
  x = 0;
  for (; i < 10; i = i + 1) {
    for (int j = 0; j < 10; j = j + 1) {
      if (j >= 7) {
        continue;
      }
      x = x + 1;
    }
  }
  printf("%d\n", x);

  return 0;
}

// CHECK: 3
// CHECK-NEXT: 5
// CHECK-NEXT: 7
// CHECK-NEXT: 30
// CHECK-NEXT: 50
// CHECK-NEXT: 70
