enum E {
  A = (0, 1),
};

// CHECK: enum_value_not_constant.c:2:9: error:   A = (0, 1),
// CHECK:                                               ^ enumerator value for 'A' is not an integer constant expression
