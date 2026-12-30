union U;

struct S {
  union U u;
};

// CHECK: field_incomplete_type.c:4:11: error:   union U u;
// CHECK:                                                ^ field has incomplete type 'union U'
