enum E {
  BASE = 1,
  NEXT = BASE + 2,
};

int global_value = NEXT;

int main() {
  __builtin_print(global_value);

  switch (NEXT) {
    case BASE + 2:
      __builtin_print(4);
      break;
    default:
      break;
  }
  return 0;
}
