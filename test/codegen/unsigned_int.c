unsigned int g_u = 100 + 200;

unsigned int udiv(unsigned int a, unsigned int b) {
  return a / b;
}

int main() {
  __builtin_print(sizeof(unsigned int));
  __builtin_print(g_u);

  unsigned int a = -1;
  unsigned int b = 2;
  int neg = -1;
  int pos = 1;

  // Unsigned vs signed comparisons (usual arithmetic conversion to unsigned).
  __builtin_print(neg < b);
  __builtin_print(neg < pos);
  __builtin_print(a > pos);
  __builtin_print(b <= a);

  // Unsigned division, modulo, and logical right shift.
  __builtin_print(a / b);
  __builtin_print(a % 10);
  __builtin_print(a >> 1);
  __builtin_print(udiv(a, 4));

  // Conditional operator with mixed signed/unsigned.
  __builtin_print((1 ? neg : b) / 2);

  // Explicit cast.
  __builtin_print((unsigned int)-1 >> 2);
  __builtin_print((char)300);

  return 0;
}
