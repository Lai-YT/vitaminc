int main() {
  int arr[3] = {1, 2, 3};
  int* ptr = &arr[0];

  *(ptr + 2) = 4;
  *(++ptr) = 3;
  int a = *(ptr++);
  int b = *ptr;
  int c = *(ptr - 2);
  int d = &arr[2] - &arr[1];

  return 0;
}
