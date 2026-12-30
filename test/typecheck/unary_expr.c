int main() {
  int i = 1;
  --i;
  ++i;
  i = +i;
  i = -i;
  i = !i;
  i = ~i;

  // Precedence
  *(int*)&i = 2;

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> i: int
// CHECK-NEXT:             IntConstExpr <2:11> 1: int
// CHECK-NEXT:         ExprStmt <3:3>
// CHECK-NEXT:           UnaryExpr <3:3> int --
// CHECK-NEXT:             IdExpr <3:5> i: int
// CHECK-NEXT:         ExprStmt <4:3>
// CHECK-NEXT:           UnaryExpr <4:3> int ++
// CHECK-NEXT:             IdExpr <4:5> i: int
// CHECK-NEXT:         ExprStmt <5:3>
// CHECK-NEXT:           SimpleAssignmentExpr <5:5> int
// CHECK-NEXT:             IdExpr <5:3> i: int
// CHECK-NEXT:             UnaryExpr <5:7> int +
// CHECK-NEXT:               IdExpr <5:8> i: int
// CHECK-NEXT:         ExprStmt <6:3>
// CHECK-NEXT:           SimpleAssignmentExpr <6:5> int
// CHECK-NEXT:             IdExpr <6:3> i: int
// CHECK-NEXT:             UnaryExpr <6:7> int -
// CHECK-NEXT:               IdExpr <6:8> i: int
// CHECK-NEXT:         ExprStmt <7:3>
// CHECK-NEXT:           SimpleAssignmentExpr <7:5> int
// CHECK-NEXT:             IdExpr <7:3> i: int
// CHECK-NEXT:             UnaryExpr <7:7> int !
// CHECK-NEXT:               IdExpr <7:8> i: int
// CHECK-NEXT:         ExprStmt <8:3>
// CHECK-NEXT:           SimpleAssignmentExpr <8:5> int
// CHECK-NEXT:             IdExpr <8:3> i: int
// CHECK-NEXT:             UnaryExpr <8:7> int ~
// CHECK-NEXT:               IdExpr <8:8> i: int
// CHECK-NEXT:         ExprStmt <11:3>
// CHECK-NEXT:           SimpleAssignmentExpr <11:13> int
// CHECK-NEXT:             UnaryExpr <11:3> int *
// CHECK-NEXT:               CastExpr <11:4> int*
// CHECK-NEXT:                 UnaryExpr <11:10> int* &
// CHECK-NEXT:                   IdExpr <11:11> i: int
// CHECK-NEXT:             IntConstExpr <11:15> 2: int
// CHECK-NEXT:         ReturnStmt <13:3>
// CHECK-NEXT:           IntConstExpr <13:10> 0: int
// CHECK-EMPTY:
