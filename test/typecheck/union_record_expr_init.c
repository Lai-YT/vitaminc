struct S {
  int x;
  int y;
};

union ValOrS {
  int val;
  struct S s;
};

int main() {
  struct S source = {2, 3};
  union ValOrS value = {.s = source};
  return value.s.x;
}
