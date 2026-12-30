int f(void) {
  return;
}

int main() {
  return f();
}

// CHECK: return_empty_non_void.c:2:3: error:   return;
// CHECK:                                       ^ non-void function should return a value
