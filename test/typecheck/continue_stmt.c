int main() {
  int i = 0;
  int sum = 0;
  do {
    i = i + 1;
    if (i == 2) {
      continue;
    }
    sum = sum + i;
  } while (i < 5);

  return sum;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> i: int
// CHECK-NEXT:             IntConstExpr <2:11> 0: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> sum: int
// CHECK-NEXT:             IntConstExpr <3:13> 0: int
// CHECK-NEXT:         WhileStmt <4:3>
// CHECK-NEXT:           // Do
// CHECK-NEXT:           CompoundStmt <4:6>
// CHECK-NEXT:             ExprStmt <5:5>
// CHECK-NEXT:               SimpleAssignmentExpr <5:7> int
// CHECK-NEXT:                 IdExpr <5:5> i: int
// CHECK-NEXT:                 BinaryExpr <5:11> int +
// CHECK-NEXT:                   IdExpr <5:9> i: int
// CHECK-NEXT:                   IntConstExpr <5:13> 1: int
// CHECK-NEXT:             IfStmt <6:5>
// CHECK-NEXT:               BinaryExpr <6:11> int ==
// CHECK-NEXT:                 IdExpr <6:9> i: int
// CHECK-NEXT:                 IntConstExpr <6:14> 2: int
// CHECK-NEXT:               // Then
// CHECK-NEXT:               CompoundStmt <6:17>
// CHECK-NEXT:                 ContinueStmt <7:7>
// CHECK-NEXT:             ExprStmt <9:5>
// CHECK-NEXT:               SimpleAssignmentExpr <9:9> int
// CHECK-NEXT:                 IdExpr <9:5> sum: int
// CHECK-NEXT:                 BinaryExpr <9:15> int +
// CHECK-NEXT:                   IdExpr <9:11> sum: int
// CHECK-NEXT:                   IdExpr <9:17> i: int
// CHECK-NEXT:           // While
// CHECK-NEXT:           BinaryExpr <10:14> int <
// CHECK-NEXT:             IdExpr <10:12> i: int
// CHECK-NEXT:             IntConstExpr <10:16> 5: int
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           IdExpr <12:10> sum: int
// CHECK-EMPTY:
