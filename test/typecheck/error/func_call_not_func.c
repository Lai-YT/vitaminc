int main() {
  int a = 1;
  return a();
}

// CHECK: func_call_not_func.c:3:10: error:   return a();
// CHECK:                                            ^ called object type 'int' is not a function or function pointer
