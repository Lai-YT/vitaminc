int main() {
  int* p = "hello";
  return 0;
}

// CHECK: str_init_ptr_incompatible.c:2:12: error:   int* p = "hello";
// CHECK:                                                     ^ initializing 'int*' with an expression of incompatible type 'char*'
