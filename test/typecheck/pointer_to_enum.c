enum Bool {
  TRUE = 0,
  FALSE = 1,
};

int main() {
  enum Bool b;
  enum Bool* bp;
  bp = &b;
  *bp = TRUE;

  enum /* unnamed */ {
    CIRCLE = 0,
    SQUARE = 1,
  }* p ;

  return 0;
}
