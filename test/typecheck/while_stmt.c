int main() {
  int count = 5;
  while (count > 0) {
    count = count - 1;
  }

  int n = 3;
  while (n > 0)
    n = n - 1;

  return count + n;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> count: int
// CHECK-NEXT:             IntConstExpr <2:15> 5: int
// CHECK-NEXT:         WhileStmt <3:3>
// CHECK-NEXT:           // While
// CHECK-NEXT:           BinaryExpr <3:16> int >
// CHECK-NEXT:             IdExpr <3:10> count: int
// CHECK-NEXT:             IntConstExpr <3:18> 0: int
// CHECK-NEXT:           // Body
// CHECK-NEXT:           CompoundStmt <3:21>
// CHECK-NEXT:             ExprStmt <4:5>
// CHECK-NEXT:               SimpleAssignmentExpr <4:11> int
// CHECK-NEXT:                 IdExpr <4:5> count: int
// CHECK-NEXT:                 BinaryExpr <4:19> int -
// CHECK-NEXT:                   IdExpr <4:13> count: int
// CHECK-NEXT:                   IntConstExpr <4:21> 1: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> n: int
// CHECK-NEXT:             IntConstExpr <7:11> 3: int
// CHECK-NEXT:         WhileStmt <8:3>
// CHECK-NEXT:           // While
// CHECK-NEXT:           BinaryExpr <8:12> int >
// CHECK-NEXT:             IdExpr <8:10> n: int
// CHECK-NEXT:             IntConstExpr <8:14> 0: int
// CHECK-NEXT:           // Body
// CHECK-NEXT:           ExprStmt <9:5>
// CHECK-NEXT:             SimpleAssignmentExpr <9:7> int
// CHECK-NEXT:               IdExpr <9:5> n: int
// CHECK-NEXT:               BinaryExpr <9:11> int -
// CHECK-NEXT:                 IdExpr <9:9> n: int
// CHECK-NEXT:                 IntConstExpr <9:13> 1: int
// CHECK-NEXT:         ReturnStmt <11:3>
// CHECK-NEXT:           BinaryExpr <11:16> int +
// CHECK-NEXT:             IdExpr <11:10> count: int
// CHECK-NEXT:             IdExpr <11:18> n: int
// CHECK-EMPTY:
