int __builtin_print(int);

int foo(int arr[3], int func(int, int));

int add(int, int);

int main() {
  int arr[3] = {1, 2, 3};
  __builtin_print(foo(arr, add));
  return 0;
}

int add(int a, int b) {
  return a + b;
}

int foo(int* arr, int (*func)(int, int)) {
  return func(func(arr[0], arr[1]), arr[2]);
}
