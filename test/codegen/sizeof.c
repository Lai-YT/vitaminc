int printf(char*, ...);

int main() {
  struct S {
    int x;
    int* p;
  };
  /* sizeof expressions */
  int x = 1;
  printf("%d\n", sizeof x);
  printf("%d\n", sizeof &x);
  int a[3];
  printf("%d\n", sizeof a);
  printf("%d\n", sizeof(1 + 1));
  printf("%d\n", sizeof sizeof a);
  struct S s;
  printf("%d\n", sizeof s);


  /* sizeof types */
  printf("%d\n", sizeof(int));
  printf("%d\n", sizeof(int*));
  printf("%d\n", sizeof(int[3]));
  printf("%d\n", sizeof(struct S));
  return 0;
}

// CHECK: 4
// CHECK-NEXT: 8
// CHECK-NEXT: 12
// CHECK-NEXT: 4
// CHECK-NEXT: 4
// CHECK-NEXT: 12
// CHECK-NEXT: 4
// CHECK-NEXT: 8
// CHECK-NEXT: 12
// CHECK-NEXT: 12
