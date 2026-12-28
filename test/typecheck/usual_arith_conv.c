int main() {
  char c = 10;
  int i = -5;
  unsigned int u = 20;

  int a1 = c + i;
  unsigned int a2 = c + u;
  unsigned int a3 = i + u;
  int cmp = i < u;
  unsigned int cond = 1 ? c : u;
  int neg_min = -(1 * -2147483648);

  return a1 + (int)a2 + (int)a3 + cmp + (int)cond + neg_min;
}
