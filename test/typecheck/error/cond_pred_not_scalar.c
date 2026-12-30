int main() {
  struct S {
    int x;
  } s;
  s ? 1 : 0;
  return 0;
}

// CHECK: cond_pred_not_scalar.c:5:3: error:   s ? 1 : 0;
// CHECK:                                      ^ used type 'struct S' where scalar type is required
