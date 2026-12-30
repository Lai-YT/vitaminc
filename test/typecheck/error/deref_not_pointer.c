int main() {
  int a = 1;
  return *a;
}

// CHECK: deref_not_pointer.c:3:11: error:   return *a;
// CHECK:                                            ^ indirection requires pointer operand ('int' invalid)
