int foo(int);

int main() {
  struct S {
    int x;
  } a = {1};
  return foo(a);
}

// CHECK: func_call_incompatible.c:7:14: error:   return foo(a);
// CHECK:                                                    ^ incompatible type for argument 0, expected 'int' but got 'struct S'
