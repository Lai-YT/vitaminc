int main() {
  int i = 0;
  do {
    i = i + 1;
  } while (i < 5);

  do
    i = i - 1;
  while (i > 0);

  return i;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> i: int
// CHECK-NEXT:             IntConstExpr <2:11> 0: int
// CHECK-NEXT:         WhileStmt <3:3>
// CHECK-NEXT:           // Do
// CHECK-NEXT:           CompoundStmt <3:6>
// CHECK-NEXT:             ExprStmt <4:5>
// CHECK-NEXT:               SimpleAssignmentExpr <4:7> int
// CHECK-NEXT:                 IdExpr <4:5> i: int
// CHECK-NEXT:                 BinaryExpr <4:11> int +
// CHECK-NEXT:                   IdExpr <4:9> i: int
// CHECK-NEXT:                   IntConstExpr <4:13> 1: int
// CHECK-NEXT:           // While
// CHECK-NEXT:           BinaryExpr <5:14> int <
// CHECK-NEXT:             IdExpr <5:12> i: int
// CHECK-NEXT:             IntConstExpr <5:16> 5: int
// CHECK-NEXT:         WhileStmt <7:3>
// CHECK-NEXT:           // Do
// CHECK-NEXT:           ExprStmt <8:5>
// CHECK-NEXT:             SimpleAssignmentExpr <8:7> int
// CHECK-NEXT:               IdExpr <8:5> i: int
// CHECK-NEXT:               BinaryExpr <8:11> int -
// CHECK-NEXT:                 IdExpr <8:9> i: int
// CHECK-NEXT:                 IntConstExpr <8:13> 1: int
// CHECK-NEXT:           // While
// CHECK-NEXT:           BinaryExpr <9:12> int >
// CHECK-NEXT:             IdExpr <9:10> i: int
// CHECK-NEXT:             IntConstExpr <9:14> 0: int
// CHECK-NEXT:         ReturnStmt <11:3>
// CHECK-NEXT:           IdExpr <11:10> i: int
// CHECK-EMPTY:
