int classify(int x) {
  int result = 0;
  if (x > 0)
    result = 1;

  if (x < 0) {
    result = -1;
  } else {
    result = result + 1;
  }

  if (x == 0)
    return 0;
  else
    return result;
}

int main() {
  return classify(2);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> classify: int (int) definition
// CHECK-NEXT:       Param <1:18> x: int
// CHECK-NEXT:       CompoundStmt <1:21>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> result: int
// CHECK-NEXT:             IntConstExpr <2:16> 0: int
// CHECK-NEXT:         IfStmt <3:3>
// CHECK-NEXT:           BinaryExpr <3:9> int >
// CHECK-NEXT:             IdExpr <3:7> x: int
// CHECK-NEXT:             IntConstExpr <3:11> 0: int
// CHECK-NEXT:           // Then
// CHECK-NEXT:           ExprStmt <4:5>
// CHECK-NEXT:             SimpleAssignmentExpr <4:12> int
// CHECK-NEXT:               IdExpr <4:5> result: int
// CHECK-NEXT:               IntConstExpr <4:14> 1: int
// CHECK-NEXT:         IfStmt <6:3>
// CHECK-NEXT:           BinaryExpr <6:9> int <
// CHECK-NEXT:             IdExpr <6:7> x: int
// CHECK-NEXT:             IntConstExpr <6:11> 0: int
// CHECK-NEXT:           // Then
// CHECK-NEXT:           CompoundStmt <6:14>
// CHECK-NEXT:             ExprStmt <7:5>
// CHECK-NEXT:               SimpleAssignmentExpr <7:12> int
// CHECK-NEXT:                 IdExpr <7:5> result: int
// CHECK-NEXT:                 UnaryExpr <7:14> int -
// CHECK-NEXT:                   IntConstExpr <7:15> 1: int
// CHECK-NEXT:           // Else
// CHECK-NEXT:           CompoundStmt <8:10>
// CHECK-NEXT:             ExprStmt <9:5>
// CHECK-NEXT:               SimpleAssignmentExpr <9:12> int
// CHECK-NEXT:                 IdExpr <9:5> result: int
// CHECK-NEXT:                 BinaryExpr <9:21> int +
// CHECK-NEXT:                   IdExpr <9:14> result: int
// CHECK-NEXT:                   IntConstExpr <9:23> 1: int
// CHECK-NEXT:         IfStmt <12:3>
// CHECK-NEXT:           BinaryExpr <12:9> int ==
// CHECK-NEXT:             IdExpr <12:7> x: int
// CHECK-NEXT:             IntConstExpr <12:12> 0: int
// CHECK-NEXT:           // Then
// CHECK-NEXT:           ReturnStmt <13:5>
// CHECK-NEXT:             IntConstExpr <13:12> 0: int
// CHECK-NEXT:           // Else
// CHECK-NEXT:           ReturnStmt <15:5>
// CHECK-NEXT:             IdExpr <15:12> result: int
// CHECK-NEXT:   ExternDecl <18:1>
// CHECK-NEXT:     FuncDecl <18:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <18:12>
// CHECK-NEXT:         ReturnStmt <19:3>
// CHECK-NEXT:           FuncCallExpr <19:10> int
// CHECK-NEXT:             CastExpr <19:10> int (*)(int)
// CHECK-NEXT:               IdExpr <19:10> classify: int (int)
// CHECK-NEXT:             IntConstExpr <19:19> 2: int
// CHECK-EMPTY:
