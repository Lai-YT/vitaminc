int main() {
  int a["abc"];
  return 0;
}

// CHECK: arr_size_not_int.c:2:9: error:   int a["abc"];
// CHECK:                                        ^ size of array has non-integer type 'char[4]'
