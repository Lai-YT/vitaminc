int printf(char*, ...);

int main() {
  int arr[3] = {1, 2, 3};
  int* ptr = &arr[1];

  ptr--;
  *(ptr + 2) = 4;
  *(++ptr) = 3;
  printf("%d\n", *(ptr++));
  printf("%d\n", *ptr);
  printf("%d\n", *(ptr - 2));
  printf("%d\n", *(--ptr));
  printf("%d\n", &arr[2] - &arr[1]);
  printf("%d\n", *(1 + &arr[0]));
  printf("%d\n", &arr[2] > &arr[1]);
  printf("%d\n", &arr[2] < &arr[1]);
  printf("%d\n", &arr[1] == &arr[1]);
  printf("%d\n", &arr[1] != &arr[1]);

  return 0;
}
