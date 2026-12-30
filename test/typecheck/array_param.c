// Any parameter of array type is adjusted to the corresponding pointer type.
int func(int a[3]) {
  // do nothing; only testing the type of a
  return 0;
}

int main() {
  int a[3] = {1, 2, 3};
  func(a);
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     FuncDecl <2:5> func: int (int*) definition
// CHECK-NEXT:       Param <2:14> a: int*
// CHECK-NEXT:       CompoundStmt <2:20>
// CHECK-NEXT:         ReturnStmt <4:3>
// CHECK-NEXT:           IntConstExpr <4:10> 0: int
// CHECK-NEXT:   ExternDecl <7:1>
// CHECK-NEXT:     FuncDecl <7:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <7:12>
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> a: int[3]
// CHECK-NEXT:             InitListExpr <8:14> int[3]
// CHECK-NEXT:               IntConstExpr <8:15> 1: int
// CHECK-NEXT:               IntConstExpr <8:18> 2: int
// CHECK-NEXT:               IntConstExpr <8:21> 3: int
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           FuncCallExpr <9:3> int
// CHECK-NEXT:             CastExpr <9:3> int (*)(int*)
// CHECK-NEXT:               IdExpr <9:3> func: int (int*)
// CHECK-NEXT:             CastExpr <9:8> int*
// CHECK-NEXT:               IdExpr <9:8> a: int[3]
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           IntConstExpr <10:10> 0: int
// CHECK-EMPTY:
