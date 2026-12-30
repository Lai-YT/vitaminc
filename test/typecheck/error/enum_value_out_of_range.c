enum E { A = 2147483647, B };

// CHECK: enum_value_out_of_range.c:1:26: error: enum E { A = 2147483647, B };
// CHECK:                                                                 ^ enumerator value outside the range of 'int'
