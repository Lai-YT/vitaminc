struct S;

struct S arr[4];

// CHECK: arr_incomplete_elem_type.c:3:10: error: struct S arr[4];
// CHECK:                                                  ^ array has incomplete element type 'struct S'
