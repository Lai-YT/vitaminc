int main() {
  int value = {1, 2};
  return 0;
}

// CHECK: scalar_init_excess.c:2:19: error:   int value = {1, 2};
// CHECK:                                                     ^ excess elements in scalar initializer
