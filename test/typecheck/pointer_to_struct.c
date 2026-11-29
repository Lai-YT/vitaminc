struct S {
  int x, y;
};

int main() {
  struct S s;
  struct S* sp;
  sp = &s;
  sp->x = 1;
  sp->y = 2;

  struct /* unnamed */ {
    int u, v;
  }* p;

  return 0;
}
