int main() {
  int a = 1;
  a[0] = 2;
  return 0;
}

// CHECK: arr_sub_not_arr.c:3:3: error:   a[0] = 2;
// CHECK:                                 ^ subscripted value is not an array or pointer
