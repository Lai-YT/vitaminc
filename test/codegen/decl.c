int printf(char*, ...);

/* Note that we cannot test whether a uninitialized auto variable has garbage
 * value or not since such value in non-deterministic.
 * Regardless of the issue mention above, the code generation should success
 * gracefully. */

int main() {
  int i;
  int j = 2;
  printf("%d\n", j);
  int a = 3, b = {1};
  printf("%d\n", a);
  printf("%d\n", b);
  return 0;
}

// CHECK: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 1
