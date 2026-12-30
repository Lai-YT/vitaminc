struct S;

void foo(struct S*);
/* no confict */
void foo(struct S*);

struct U;

/* conflict */
void foo(struct U*) {}

// CHECK: func_decl_conflicting_incomplete_types.c:10:6: error: void foo(struct U*) {}
// CHECK:                                                            ^ conflicting types for 'foo'; was 'void (struct S*)'
