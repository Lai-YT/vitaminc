struct S {
  int x;
};

int main() {
  struct S s;
  0 ? s : 1;
  return 0;
}

// CHECK: cond_expr_incompatible_record.c:7:5: error:   0 ? s : 1;
// CHECK:                                                 ^ incompatible operand types ('struct S' and 'int')
