int __builtin_print(int);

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
  __builtin_print(copy.x);
  __builtin_print(copy.y);
  __builtin_print(*copy.p);
  union ValOrPtr vop = {.val = 4};
  union ValOrPtr vop1 = vop;
  __builtin_print(vop1.val);
  vop1.ptr = &a;
  __builtin_print(*vop1.ptr);
  union ValOrS vos = {.s = source};
  __builtin_print(vos.s.x);
  __builtin_print(vos.s.y);
  __builtin_print(*vos.s.p);
  union ValOrS vos1 = vos;
  __builtin_print(vos1.s.x);
  __builtin_print(vos1.s.y);
  __builtin_print(*vos1.s.p);
  vos1.val = 5;
  __builtin_print(vos1.val);
  return 0;
}
