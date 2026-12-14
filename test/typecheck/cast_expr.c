char g_c = 65;
unsigned int g_u = 10 + 20;

char to_char(int x) {
  return x;
}

unsigned int to_uint(char c) {
  return c;
}

int main() {
  char c = 10;
  unsigned int u = 20;
  unsigned u2 = 30;
  int i = c;
  int j = u;

  // Integer promotions.
  int p1 = +c;
  int p2 = -c;
  int p3 = ~c;
  int p4 = c << 1;

  // Usual arithmetic conversions.
  int a1 = c + i;
  unsigned int a2 = c + u;
  unsigned int a3 = i + u;
  int cmp = i < u;
  unsigned int cond = 1 ? c : u;
  -(1 * -2147483648);

  // Assignment and function call conversions.
  c = i;
  u = i;
  u = to_uint(i);
  c = to_char(u2);

  // Explicit casts.
  char ec = (char)300;
  unsigned int eu = (unsigned int)-1;
  int ei = (int)u;
  char ep = (int)&ec;

  int sc = sizeof(char);
  int su = sizeof(unsigned int);

  return 0;
}
