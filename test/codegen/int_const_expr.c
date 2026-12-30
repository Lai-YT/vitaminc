int printf(char*, ...);

enum SignedICE {
  S_ADD = 10 + 3,
  S_SUB = 10 - 3,
  S_MUL = 10 * 3,
  S_DIV = 10 / 3,
  S_MOD = 10 % 3,
  S_NEG_DIV = -10 / 3,
  S_NEG_MOD = -10 % 3,

  S_SHL = 1 << 4,
  S_SHR = 32 >> 2,
  S_AND = 12 & 10,
  S_OR  = 12 | 10,
  S_XOR = 12 ^ 10,

  S_LT  = -1 < 1,
  S_LE  = 3 <= 3,
  S_GT  = 5 > 2,
  S_GE  = 5 >= 6,
  S_EQ  = 4 == 4,
  S_NE  = 4 != 5,

  S_LAND = (1 && 2) + (0 && 5),
  S_LOR  = (0 || 2) + (1 || 0),

  S_UNARY = (+5) + (-3) + (~0) + (!0) + (!5),
  S_COND  = (1 ? 10 : 99) + (0 ? 99 : 20),
  S_SIZEOF = sizeof(int) + sizeof(char[3]),
};

enum UnsignedICE {
  U_ADD = (unsigned)10 + 3,
  U_SUB = (unsigned)10 - 3,
  U_MUL = (unsigned)10 * 3,
  U_DIV = (unsigned)10 / 3,
  U_MOD = (unsigned)10 % 3,
  U_SHL = (unsigned)1 << 4,
  U_SHR = (unsigned)32 >> 2,
  U_AND = (unsigned)12 & 10,
  U_OR  = (unsigned)12 | 10,
  U_XOR = (unsigned)12 ^ 10,
  U_CMP = ((unsigned)-1 < (unsigned)1),
};

int main(void) {
  printf("%d %d %d %d %d %d %d\n",
         S_ADD, S_SUB, S_MUL, S_DIV, S_MOD, S_NEG_DIV, S_NEG_MOD);
  printf("%d %d %d %d %d\n", S_SHL, S_SHR, S_AND, S_OR, S_XOR);
  printf("%d %d %d %d %d %d\n", S_LT, S_LE, S_GT, S_GE, S_EQ, S_NE);
  printf("%d %d %d %d %d\n", S_LAND, S_LOR, S_UNARY, S_COND, S_SIZEOF);
  printf("%d %d %d %d %d %d %d %d %d %d %d\n",
         U_ADD, U_SUB, U_MUL, U_DIV, U_MOD,
         U_SHL, U_SHR, U_AND, U_OR, U_XOR, U_CMP);
  return 0;
}

// CHECK: 13 7 30 3 1 -3 -1
// CHECK-NEXT: 16 8 8 14 6
// CHECK-NEXT: 1 1 1 0 1 1
// CHECK-NEXT: 1 2 2 30 7
// CHECK-NEXT: 13 7 30 3 1 16 8 8 14 6 0
