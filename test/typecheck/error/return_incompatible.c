struct S { int x; };

int foo() {
  struct S s;
  return s;
}

// CHECK: return_incompatible.c:5:10: error:   return s;
// CHECK:                                             ^ returning 'struct S' from a function with incompatible result type 'int'
