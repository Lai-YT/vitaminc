int main() {
  void* p;
  sizeof(*p);
}

// CHECK: sizeof_incomplete.c:3:10: error:   sizeof(*p);
// CHECK:                                           ^ invalid application of 'sizeof' to an incomplete type 'void'
