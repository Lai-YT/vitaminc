enum { X, X };

// CHECK: enum_const_decl_redefinition.c:1:11: error: enum { X, X };
// CHECK:                                                       ^ redefinition of enumerator 'X'
