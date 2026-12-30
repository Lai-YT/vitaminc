int main() {
  int* p;
  int a[2] = {1, p};
  return 0;
}

// CHECK: arr_decl_init_incompatible.c:3:18: error:   int a[2] = {1, p};
// CHECK:                                                            ^ initializing 'int' with an expression of incompatible type 'int*'
