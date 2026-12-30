int printf(char*, ...);

/* Function definitions are tested together since one cannot test function calls
 * without function definitions. */

int five(/* no parameter */) {
  return 5;
}

int sum(int a, int b, int c) {
  return a + b + c;
}

int add_five(int d) {
  return d + five();
}

int unreachable_after_return1() {
  return 1;
  2;
  3;
}

int unreachable_after_return2() {
  return 2;
  return 1;
}

int variadic(int a, int b, ...) {
  return a + b;
}

int main() {
  printf("%d\n", add_five(sum(1, 2, 3) + 4));
  printf("%d\n", unreachable_after_return1());
  printf("%d\n", unreachable_after_return2());
  printf("%d\n", variadic(1, 2));
  printf("%d\n", variadic(1, 2, 3));
  return 0;
}

// CHECK: 15
// CHECK-NEXT: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 3
