enum E { A, B };
int main() {
  enum E e = A;
  switch (e) {
    case A:
    case A:
      return 1;
  }
  return 0;
}

// CHECK: case_duplicate.c:6:10: error:     case A:
// CHECK:                                        ^ duplicate case value '0'
