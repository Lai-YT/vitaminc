int main() {
  int a = 1;
  struct S {
    int x;
  } b;
  b = a;
  return 0;
}

// CHECK: assign_incompatible.c:6:5: error:   b = a;
// CHECK:                                       ^ assigning to 'struct S' from incompatible type 'int'
