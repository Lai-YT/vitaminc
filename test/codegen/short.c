int printf(char*, ...);

short global_short = -1234;
unsigned short global_ushort = 65000;

short echo_short(short value) {
  return value;
}

unsigned short echo_ushort(unsigned short value) {
  return value;
}

struct Values {
  short s;
  unsigned short u;
};

int main(void) {
  // CHECK: 2 2
  printf("%d %d\n", sizeof(short), sizeof(unsigned short));
  // CHECK-NEXT: -1234 65000
  printf("%hd %hu\n", global_short, global_ushort);

  short s = echo_short(-123);
  unsigned short u = echo_ushort(60000);
  // CHECK-NEXT: -123 60000
  printf("%hd %hu\n", s, u);

  long wide_signed = s;
  long wide_unsigned = u;
  long narrowing_source = 65530;
  short narrowed = narrowing_source;
  unsigned short wrapped = -1;
  // CHECK-NEXT: -123 60000 -6 65535
  printf("%ld %ld %hd %hu\n", wide_signed, wide_unsigned, narrowed, wrapped);

  short arr[2] = {-300, 400};
  unsigned short uarr[1] = {50000};
  // CHECK-NEXT: -300 400 50000
  printf("%hd %hd %hu\n", arr[0], arr[1], uarr[0]);

  struct Values values = {-7, 65530};
  // CHECK-NEXT: -7 65530
  printf("%hd %hu\n", values.s, values.u);

  s = 5;
  ++s;
  // CHECK-NEXT: 6
  printf("%hd\n", s);
  u = 65534;
  u++;
  // CHECK-NEXT: 65535
  printf("%hu\n", u);
  u++;
  // CHECK-NEXT: 0
  printf("%hu\n", u);

  // CHECK-NEXT: -1 65535 65536
  printf("%hd %hu %d\n", (short)65535, (unsigned short)-1,
         (unsigned short)65535 + (unsigned short)1);
  return 0;
}
