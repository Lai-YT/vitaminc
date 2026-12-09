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
