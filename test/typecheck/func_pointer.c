int add(int a, int b) {
  return a + b;
}

int main() {
  int (*p)(int, int);
  p = add;
  int c = p(2, 3);
  p = &add;
  int d = (*p)(1, 2);

  // Array to function pointers.
  int (*ap[4])(int, int);
  ap[0] = add;

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> add: int (int, int) definition
// CHECK-NEXT:       Param <1:13> a: int
// CHECK-NEXT:       Param <1:20> b: int
// CHECK-NEXT:       CompoundStmt <1:23>
// CHECK-NEXT:         ReturnStmt <2:3>
// CHECK-NEXT:           BinaryExpr <2:12> int +
// CHECK-NEXT:             IdExpr <2:10> a: int
// CHECK-NEXT:             IdExpr <2:14> b: int
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <5:12>
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:9> p: int (*)(int, int)
// CHECK-NEXT:         ExprStmt <7:3>
// CHECK-NEXT:           SimpleAssignmentExpr <7:5> int (*)(int, int)
// CHECK-NEXT:             IdExpr <7:3> p: int (*)(int, int)
// CHECK-NEXT:             CastExpr <7:7> int (*)(int, int)
// CHECK-NEXT:               IdExpr <7:7> add: int (int, int)
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> c: int
// CHECK-NEXT:             FuncCallExpr <8:11> int
// CHECK-NEXT:               IdExpr <8:11> p: int (*)(int, int)
// CHECK-NEXT:               IntConstExpr <8:13> 2: int
// CHECK-NEXT:               IntConstExpr <8:16> 3: int
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           SimpleAssignmentExpr <9:5> int (*)(int, int)
// CHECK-NEXT:             IdExpr <9:3> p: int (*)(int, int)
// CHECK-NEXT:             UnaryExpr <9:7> int (*)(int, int) &
// CHECK-NEXT:               IdExpr <9:8> add: int (int, int)
// CHECK-NEXT:         DeclStmt <10:3>
// CHECK-NEXT:           VarDecl <10:7> d: int
// CHECK-NEXT:             FuncCallExpr <10:11> int
// CHECK-NEXT:               CastExpr <10:12> int (*)(int, int)
// CHECK-NEXT:                 UnaryExpr <10:12> int (int, int) *
// CHECK-NEXT:                   IdExpr <10:13> p: int (*)(int, int)
// CHECK-NEXT:               IntConstExpr <10:16> 1: int
// CHECK-NEXT:               IntConstExpr <10:19> 2: int
// CHECK-NEXT:         DeclStmt <13:3>
// CHECK-NEXT:           VarDecl <13:9> ap: int (*)(int, int)[4]
// CHECK-NEXT:         ExprStmt <14:3>
// CHECK-NEXT:           SimpleAssignmentExpr <14:9> int (*)(int, int)
// CHECK-NEXT:             ArrSubExpr <14:3> int (*)(int, int)
// CHECK-NEXT:               CastExpr <14:3> int (*)(int, int)*
// CHECK-NEXT:                 IdExpr <14:3> ap: int (*)(int, int)[4]
// CHECK-NEXT:               IntConstExpr <14:6> 0: int
// CHECK-NEXT:             CastExpr <14:11> int (*)(int, int)
// CHECK-NEXT:               IdExpr <14:11> add: int (int, int)
// CHECK-NEXT:         ReturnStmt <16:3>
// CHECK-NEXT:           IntConstExpr <16:10> 0: int
// CHECK-EMPTY:
