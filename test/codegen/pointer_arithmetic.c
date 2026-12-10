int __builtin_print(int);
int main() {
  int arr[3] = {1, 2, 3};
  int* ptr = &arr[1];

  ptr--;
  *(ptr + 2) = 4;
  *(++ptr) = 3;
  __builtin_print(*(ptr++));
  __builtin_print(*ptr);
  __builtin_print(*(ptr - 2));
  __builtin_print(*(--ptr));
  __builtin_print(&arr[2] - &arr[1]);
  __builtin_print(*(1 + &arr[0]));
  __builtin_print(&arr[2] > &arr[1]);
  __builtin_print(&arr[2] < &arr[1]);
  __builtin_print(&arr[1] == &arr[1]);
  __builtin_print(&arr[1] != &arr[1]);

  return 0;
}
