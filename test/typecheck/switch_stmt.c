int main() {
  int a = 1;
  switch (a) {
    case 1:
      a = 2;
      break;
    case 2:
      a = 3;
      break;
    default:
      a = 4;
  }
  return a;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int
// CHECK-NEXT:             IntConstExpr <2:11> 1: int
// CHECK-NEXT:         SwitchStmt <3:3>
// CHECK-NEXT:           IdExpr <3:11> a: int
// CHECK-NEXT:           CompoundStmt <3:14>
// CHECK-NEXT:             CaseStmt <4:5>
// CHECK-NEXT:               IntConstExpr <4:10> 1: int
// CHECK-NEXT:               ExprStmt <5:7>
// CHECK-NEXT:                 SimpleAssignmentExpr <5:9> int
// CHECK-NEXT:                   IdExpr <5:7> a: int
// CHECK-NEXT:                   IntConstExpr <5:11> 2: int
// CHECK-NEXT:             BreakStmt <6:7>
// CHECK-NEXT:             CaseStmt <7:5>
// CHECK-NEXT:               IntConstExpr <7:10> 2: int
// CHECK-NEXT:               ExprStmt <8:7>
// CHECK-NEXT:                 SimpleAssignmentExpr <8:9> int
// CHECK-NEXT:                   IdExpr <8:7> a: int
// CHECK-NEXT:                   IntConstExpr <8:11> 3: int
// CHECK-NEXT:             BreakStmt <9:7>
// CHECK-NEXT:             DefaultStmt <10:5>
// CHECK-NEXT:               ExprStmt <11:7>
// CHECK-NEXT:                 SimpleAssignmentExpr <11:9> int
// CHECK-NEXT:                   IdExpr <11:7> a: int
// CHECK-NEXT:                   IntConstExpr <11:11> 4: int
// CHECK-NEXT:         ReturnStmt <13:3>
// CHECK-NEXT:           IdExpr <13:10> a: int
// CHECK-EMPTY:
