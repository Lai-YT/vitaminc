int printf(char*, ...);

long g_l = 3000000000;
unsigned long g_ul = 4000000000;
long long g_ll = -5000000000;
unsigned long long g_ull = 6000000000;
unsigned long long g_ull_max = (unsigned long long)-1;

long add_long(long a, long long b) {
  return a + b;
}

unsigned long long mix_unsigned(unsigned int u, unsigned long ul,
                                unsigned long long ull) {
  return u + ul + ull;
}

int main(void) {
  // CHECK: 8 8 8 8
  printf("%u %u %u %u\n", sizeof(long), sizeof(unsigned long),
         sizeof(long long), sizeof(unsigned long long));

  // CHECK-NEXT: 3000000000 4000000000 -5000000000 6000000000
  printf("%ld %lu %lld %llu\n", g_l, g_ul, g_ll, g_ull);

  // CHECK-NEXT: 18446744073709551615 1
  printf("%llu %d\n", g_ull_max, ((unsigned long long)-1 > 0));

  // CHECK-NEXT: -2000000000
  printf("%ld\n", add_long(g_l, g_ll));

  // CHECK-NEXT: 10000000005
  printf("%llu\n", mix_unsigned(5, g_ul, g_ull));

  long l = -10;
  unsigned long ul = 5;
  // CHECK-NEXT: 1 0
  printf("%d %d\n", l > ul, (long)ul < l);

  long a = 3000000000;
  a++;
  // CHECK-NEXT: 3000000001
  printf("%ld\n", a);
  --a;
  // CHECK-NEXT: 3000000000
  printf("%ld\n", a);

  switch (g_ll) {
    case -5000000000:
      // CHECK-NEXT: matched
      printf("matched\n");
      break;
    default:
      printf("missed\n");
      break;
  }

  int arr[4] = {10, 20, 30, 40};
  long idx = 2;
  // CHECK-NEXT: 30 40
  printf("%d %d\n", arr[idx], *(arr + idx + 1));

  return 0;
}
