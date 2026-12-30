struct S {
  int x, y;
} s1;

struct S s2 = s1;

// CHECK: global_record_init_not_constant.c:5:15: error: struct S s2 = s1;
// CHECK:                                                              ^ initializer element is not a compile-time constant
