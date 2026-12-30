int printf(char*, ...);

int main() {
  goto first;
second:
  printf("%d\n", 2);
  goto third;
first:
  printf("%d\n", 1);
  goto second;
third:
  printf("%d\n", 3);

  return 0;
}

// CHECK: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 3
