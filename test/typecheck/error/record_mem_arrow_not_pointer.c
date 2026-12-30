int main() {
  struct S {
    int x;
  } a;
  a->x = 1;
  return 0;
}

// CHECK: record_mem_arrow_not_pointer.c:5:3: error:   a->x = 1;
// CHECK:                                              ^ member reference type 'struct S' is not a pointer
