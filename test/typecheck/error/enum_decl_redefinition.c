enum E { X };
enum E { X };

// CHECK: enum_decl_redefinition.c:2:6: error: enum E { X };
// CHECK:                                           ^ redefinition of 'E'
