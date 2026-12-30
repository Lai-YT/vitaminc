int printf(char*, ...);

int* global_ptr;

int main() {
  int values[2] = {7, 8};
  global_ptr = &values[0];

  printf("%d\n", global_ptr[1]);
  global_ptr[1] = 9;
  printf("%d\n", values[1]);

  int* local_ptr = &values[0];
  printf("%d\n", local_ptr[0]);
  local_ptr[0] = 11;
  printf("%d\n", values[0]);

  return 0;
}

// CHECK: 8
// CHECK-NEXT: 9
// CHECK-NEXT: 7
// CHECK-NEXT: 11
