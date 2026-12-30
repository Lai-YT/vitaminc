int main() {
  struct S {
    int x;
  } a;
  a.y = 1;
  return 0;
}

// CHECK: record_mem_not_mem.c:5:3: error:   a.y = 1;
// CHECK:                                    ^ no member named 'y' in 'struct S'
