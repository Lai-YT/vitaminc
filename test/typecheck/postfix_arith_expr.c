int main() {
  int a = 0;
  a++;
  a--;

  int* b = &a;
  b++;
  // *b is now garbage value
  b--;
  // *b is now a

  return a;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int
// CHECK-NEXT:             IntConstExpr <2:11> 0: int
// CHECK-NEXT:         ExprStmt <3:3>
// CHECK-NEXT:           PostfixArithExpr <3:3> int ++
// CHECK-NEXT:             IdExpr <3:3> a: int
// CHECK-NEXT:         ExprStmt <4:3>
// CHECK-NEXT:           PostfixArithExpr <4:3> int --
// CHECK-NEXT:             IdExpr <4:3> a: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:8> b: int*
// CHECK-NEXT:             UnaryExpr <6:12> int* &
// CHECK-NEXT:               IdExpr <6:13> a: int
// CHECK-NEXT:         ExprStmt <7:3>
// CHECK-NEXT:           PostfixArithExpr <7:3> int* ++
// CHECK-NEXT:             IdExpr <7:3> b: int*
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           PostfixArithExpr <9:3> int* --
// CHECK-NEXT:             IdExpr <9:3> b: int*
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           IdExpr <12:10> a: int
// CHECK-EMPTY:
