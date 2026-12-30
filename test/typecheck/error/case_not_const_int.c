enum E { A, B };
int main() {
  enum E e = A;
  enum E b = B;
  switch (e) {
    case b:
      return 1;
  }
  return 0;
}

// CHECK: case_not_const_int.c:6:10: error:     case b:
// CHECK:                                            ^ expression is not an integer constant expression
