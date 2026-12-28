void do_nothing(void) {
  return;
}

char to_char(int x) {
  return x;
}

int to_int(char c) {
  return c;
}

int main() {
  do_nothing();
  char c = to_char(65);
  return to_int(c);
}
