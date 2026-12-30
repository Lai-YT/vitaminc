int main() {
  int a = 10;
  int* pa = &a;
  int** ppa = &pa;

  int b = 20;
  int* pb = &b;
  *ppa = pb;

  **ppa = 30;

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int
// CHECK-NEXT:             IntConstExpr <2:11> 10: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:8> pa: int*
// CHECK-NEXT:             UnaryExpr <3:13> int* &
// CHECK-NEXT:               IdExpr <3:14> a: int
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:9> ppa: int**
// CHECK-NEXT:             UnaryExpr <4:15> int** &
// CHECK-NEXT:               IdExpr <4:16> pa: int*
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> b: int
// CHECK-NEXT:             IntConstExpr <6:11> 20: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:8> pb: int*
// CHECK-NEXT:             UnaryExpr <7:13> int* &
// CHECK-NEXT:               IdExpr <7:14> b: int
// CHECK-NEXT:         ExprStmt <8:3>
// CHECK-NEXT:           SimpleAssignmentExpr <8:8> int*
// CHECK-NEXT:             UnaryExpr <8:3> int* *
// CHECK-NEXT:               IdExpr <8:4> ppa: int**
// CHECK-NEXT:             IdExpr <8:10> pb: int*
// CHECK-NEXT:         ExprStmt <10:3>
// CHECK-NEXT:           SimpleAssignmentExpr <10:9> int
// CHECK-NEXT:             UnaryExpr <10:3> int *
// CHECK-NEXT:               UnaryExpr <10:4> int* *
// CHECK-NEXT:                 IdExpr <10:5> ppa: int**
// CHECK-NEXT:             IntConstExpr <10:11> 30: int
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           IntConstExpr <12:10> 0: int
// CHECK-EMPTY:
