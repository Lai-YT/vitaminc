int main() {
  /* sizeof expressions */
  int x = 1;
  sizeof x;
  sizeof &x;
  int a[3];
  sizeof a;
  sizeof(1 + 1);

  /* sizeof types */
  sizeof(int);
  sizeof(int*);
  sizeof(int[3]);
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> x: int
// CHECK-NEXT:             IntConstExpr <3:11> 1: int
// CHECK-NEXT:         ExprStmt <4:3>
// CHECK-NEXT:           UnaryExpr <4:3> unsigned int sizeof
// CHECK-NEXT:             IdExpr <4:10> x: int
// CHECK-NEXT:         ExprStmt <5:3>
// CHECK-NEXT:           UnaryExpr <5:3> unsigned int sizeof
// CHECK-NEXT:             UnaryExpr <5:10> int* &
// CHECK-NEXT:               IdExpr <5:11> x: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> a: int[3]
// CHECK-NEXT:         ExprStmt <7:3>
// CHECK-NEXT:           UnaryExpr <7:3> unsigned int sizeof
// CHECK-NEXT:             IdExpr <7:10> a: int[3]
// CHECK-NEXT:         ExprStmt <8:3>
// CHECK-NEXT:           UnaryExpr <8:3> unsigned int sizeof
// CHECK-NEXT:             BinaryExpr <8:12> int +
// CHECK-NEXT:               IntConstExpr <8:10> 1: int
// CHECK-NEXT:               IntConstExpr <8:14> 1: int
// CHECK-NEXT:         ExprStmt <11:3>
// CHECK-NEXT:           UnaryExpr <11:3> unsigned int sizeof
// CHECK-NEXT:             int
// CHECK-NEXT:         ExprStmt <12:3>
// CHECK-NEXT:           UnaryExpr <12:3> unsigned int sizeof
// CHECK-NEXT:             int*
// CHECK-NEXT:         ExprStmt <13:3>
// CHECK-NEXT:           UnaryExpr <13:3> unsigned int sizeof
// CHECK-NEXT:             int[3]
// CHECK-NEXT:         ReturnStmt <14:3>
// CHECK-NEXT:           IntConstExpr <14:10> 0: int
// CHECK-EMPTY:
