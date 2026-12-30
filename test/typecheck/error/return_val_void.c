void f(void) {
  return 1;
}

int main() {
  f();
  return 0;
}

// CHECK: return_val_void.c:2:3: error:   return 1;
// CHECK:                                 ^ void function should not return a value
