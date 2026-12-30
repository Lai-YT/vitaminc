enum E { A, B };
int main() {
  int* a;
  switch (a) {
    case A:
      return 1;
  }
  return 0;
}

// CHECK: switch_not_int.c:4:11: error:   switch (a) {
// CHECK:                                         ^ statement requires expression of integer type, not 'int*'
