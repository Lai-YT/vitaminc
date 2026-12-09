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
