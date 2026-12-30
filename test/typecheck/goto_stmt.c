int main() {
  int i = 0;
  {
  begin:
    i = i + 1;
  }
  // Since label is of function scope,
  // it should still be visible here.
  goto begin;
  // Not a redeclaration because their scopes are different.
  int begin;
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> i: int
// CHECK-NEXT:             IntConstExpr <2:11> 0: int
// CHECK-NEXT:         CompoundStmt <3:3>
// CHECK-NEXT:           IdLabeledStmt <4:3> begin
// CHECK-NEXT:             ExprStmt <5:5>
// CHECK-NEXT:               SimpleAssignmentExpr <5:7> int
// CHECK-NEXT:                 IdExpr <5:5> i: int
// CHECK-NEXT:                 BinaryExpr <5:11> int +
// CHECK-NEXT:                   IdExpr <5:9> i: int
// CHECK-NEXT:                   IntConstExpr <5:13> 1: int
// CHECK-NEXT:         GotoStmt <9:3> begin
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           VarDecl <11:7> begin: int
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           IntConstExpr <12:10> 0: int
// CHECK-EMPTY:
