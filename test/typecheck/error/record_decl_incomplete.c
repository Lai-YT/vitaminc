int main() {
  struct S s;
  return 0;
}

// CHECK: record_decl_incomplete.c:2:12: error:   struct S s;
// CHECK:                                                  ^ variable has incomplete type 'struct S'
