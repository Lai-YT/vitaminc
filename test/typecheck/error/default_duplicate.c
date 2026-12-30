enum E { A, B };
int main() {
  enum E e = A;
  switch (e) {
    case A:
    case B:
    default:
      return 1;
    default:
      return 1;
  }
  return 0;
}

// CHECK: default_duplicate.c:9:5: error:     default:
// CHECK:                                     ^ multiple 'default' labels in one switch
