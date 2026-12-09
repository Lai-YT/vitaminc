enum E {
  BASE = 3,
  NEXT = BASE + 2,
  AFTER,
  TWICE = NEXT << 1,
  CHOICE = 1 ? TWICE : 0,
};

int values[8] = {[BASE + 1] = NEXT, [AFTER] = TWICE};

int main() {
  switch (NEXT) {
    case BASE + 2:
      return AFTER;
  }
  return values[4];
}
