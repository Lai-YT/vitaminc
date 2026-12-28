union Value {
  int i;
  char c;
};

int main() {
  union Value src = {42};
  union Value dst = src;
  return dst.i;
}
