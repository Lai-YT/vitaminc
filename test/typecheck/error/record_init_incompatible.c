struct S {
  int member;
};

int main() {
  int scalar = 1;
  struct S value = scalar;
  return 0;
}

// CHECK: record_init_incompatible.c:7:20: error:   struct S value = scalar;
// CHECK:                                                            ^ initializing 'struct S' with an expression of incompatible type 'int'
