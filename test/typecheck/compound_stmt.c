int main() {
  int x = 1;
  int y = 2;
  {
    int x = 10;
    y = y + x;
  }
  return x + y;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> x: int
// CHECK-NEXT:             IntConstExpr <2:11> 1: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> y: int
// CHECK-NEXT:             IntConstExpr <3:11> 2: int
// CHECK-NEXT:         CompoundStmt <4:3>
// CHECK-NEXT:           DeclStmt <5:5>
// CHECK-NEXT:             VarDecl <5:9> x: int
// CHECK-NEXT:               IntConstExpr <5:13> 10: int
// CHECK-NEXT:           ExprStmt <6:5>
// CHECK-NEXT:             SimpleAssignmentExpr <6:7> int
// CHECK-NEXT:               IdExpr <6:5> y: int
// CHECK-NEXT:               BinaryExpr <6:11> int +
// CHECK-NEXT:                 IdExpr <6:9> y: int
// CHECK-NEXT:                 IdExpr <6:13> x: int
// CHECK-NEXT:         ReturnStmt <8:3>
// CHECK-NEXT:           BinaryExpr <8:12> int +
// CHECK-NEXT:             IdExpr <8:10> x: int
// CHECK-NEXT:             IdExpr <8:14> y: int
// CHECK-EMPTY:
