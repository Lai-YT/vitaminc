struct S;

int main(void) {
  struct S* p = 0;
  return p->x;
}

// CHECK: record_ptr_incomplete.c:5:10: error:   return p->x;
// CHECK:                                               ^ no member named 'x' in 'struct S'
