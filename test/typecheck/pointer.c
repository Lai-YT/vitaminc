int main() {
  int a = 10;
  int* b;
  int* c = &a;
  b = c;
  *b = 5;
  return *c;
}
