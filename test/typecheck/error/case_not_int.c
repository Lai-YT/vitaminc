enum E { A, B };
int main() {
  enum E e = A;
  switch (e) {
    case &e:
      return 1;
  }
  return 0;
}
