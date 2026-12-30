int foo(int);

int main() {
  return foo();
}

// CHECK: func_call_too_few.c:4:10: error:   return foo();
// CHECK:                                           ^ too few arguments to function call, expected 1, have 0
