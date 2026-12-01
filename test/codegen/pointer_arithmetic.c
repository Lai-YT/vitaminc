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

  return 0;
}
