struct S {
  int member;
};

int main() {
  struct S source = {42};
  struct S copy1 = source;
  return copy1.member;
}
