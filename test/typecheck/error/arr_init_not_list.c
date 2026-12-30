int main() {
  int values[2] = 1;
  return 0;
}

// CHECK: arr_init_not_list.c:2:19: error:   int values[2] = 1;
// CHECK:                                                    ^ array initializer must be an initializer list
