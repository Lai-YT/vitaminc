int main() {
  ;
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         ExprStmt <2:3>
// CHECK-NEXT:           NullStmt <2:3>
// CHECK-NEXT:         ReturnStmt <3:3>
// CHECK-NEXT:           IntConstExpr <3:10> 0: int
// CHECK-EMPTY:
