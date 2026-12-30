int printf(char*, ...);

struct S {
  int x;
  int y;
  int* p;
};

union ValOrPtr {
  int val;
  int* ptr;
};

union ValOrS {
  int val;
  struct S s;
};

int main() {
  int a = 1;
  struct S source = {2, 3, &a};
  struct S copy = source;
  printf("%d\n", copy.x);
  printf("%d\n", copy.y);
  printf("%d\n", *copy.p);
  union ValOrPtr vop = {4};
  union ValOrPtr vop1 = vop;
  printf("%d\n", vop1.val);
  vop1.ptr = &a;
  printf("%d\n", *vop1.ptr);
  union ValOrS vos;
  vos.s = source;
  printf("%d\n", vos.s.x);
  printf("%d\n", vos.s.y);
  printf("%d\n", *vos.s.p);
  union ValOrS vos1 = vos;
  printf("%d\n", vos1.s.x);
  printf("%d\n", vos1.s.y);
  printf("%d\n", *vos1.s.p);
  vos1.val = 5;
  printf("%d\n", vos1.val);
  return 0;
}

// CHECK: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 1
// CHECK-NEXT: 4
// CHECK-NEXT: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 1
// CHECK-NEXT: 2
// CHECK-NEXT: 3
// CHECK-NEXT: 1
// CHECK-NEXT: 5
