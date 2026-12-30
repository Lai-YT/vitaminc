int main() {
  int a = 10;
  int* b;
  int* c = &a;
  b = c;
  *b = 5;
  return *c;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int
// CHECK-NEXT:             IntConstExpr <2:11> 10: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:8> b: int*
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:8> c: int*
// CHECK-NEXT:             UnaryExpr <4:12> int* &
// CHECK-NEXT:               IdExpr <4:13> a: int
// CHECK-NEXT:         ExprStmt <5:3>
// CHECK-NEXT:           SimpleAssignmentExpr <5:5> int*
// CHECK-NEXT:             IdExpr <5:3> b: int*
// CHECK-NEXT:             IdExpr <5:7> c: int*
// CHECK-NEXT:         ExprStmt <6:3>
// CHECK-NEXT:           SimpleAssignmentExpr <6:6> int
// CHECK-NEXT:             UnaryExpr <6:3> int *
// CHECK-NEXT:               IdExpr <6:4> b: int*
// CHECK-NEXT:             IntConstExpr <6:8> 5: int
// CHECK-NEXT:         ReturnStmt <7:3>
// CHECK-NEXT:           UnaryExpr <7:10> int *
// CHECK-NEXT:             IdExpr <7:11> c: int*
// CHECK-EMPTY:
