struct S {
  int member;
};
struct S {
  int member;
};

// CHECK: record_decl_redefinition.c:4:8: error: struct S {
// CHECK:                                               ^ redefinition of 'S'
