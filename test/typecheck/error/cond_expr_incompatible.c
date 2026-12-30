int main() {
  int a = 1;
  return a ? a : &a;
}

// CHECK: cond_expr_incompatible.c:3:12: error:   return a ? a : &a;
// CHECK:                                                  ^ incompatible operand types ('int' and 'int*')
