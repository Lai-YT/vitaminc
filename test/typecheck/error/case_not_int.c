enum E { A, B };
int main() {
  enum E e = A;
  switch (e) {
    case &e:
      return 1;
  }
  return 0;
}

// CHECK: case_not_int.c:5:10: error:     case &e:
// CHECK:                                      ^ integer constant expression must have integer type, not 'enum E*'
