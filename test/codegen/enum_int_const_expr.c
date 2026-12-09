enum E {
  BASE = 1,
  NEXT = BASE + 2,
};

int global_values[4] = {[BASE + 1] = NEXT};
int global_value = NEXT;

int main() {
  int values[4] = {[BASE + 1] = NEXT};
  __builtin_print(values[2]);
  __builtin_print(global_values[2]);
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
