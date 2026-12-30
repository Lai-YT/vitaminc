int main() {}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         ReturnStmt <invalid loc>
// CHECK-NEXT:           IntConstExpr <invalid loc> 0: int
// CHECK-EMPTY:
