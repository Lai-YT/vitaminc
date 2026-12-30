int foo(int);

int main() {
  return foo(1, 2);
}

// CHECK: func_call_too_many.c:4:17: error:   return foo(1, 2);
// CHECK:                                                   ^ too many arguments to function call, expected 1, have 2
