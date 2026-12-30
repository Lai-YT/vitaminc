struct {
  int x;
} value;
enum E {
  A = value,
};

// CHECK: enum_value_not_int.c:5:7: error:   A = value,
// CHECK:                                        ^ enumerator value must have integer type
