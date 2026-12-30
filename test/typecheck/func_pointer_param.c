int add(int a, int b) {
  return a + b;
}

int call(int (*p)(int, int), int a, int b) {
  return p(a, b);
}

// Any parameter of function type is adjusted to the corresponding pointer type.
int call_decay(int p(int, int), int a, int b) {
  // do nothing; only testing the type of p
  return 0;
}

int main() {
  int (*c)(int (*)(int, int), int, int) = call;
  c(add, 1, 2);
  c = call_decay;
  c(add, 1, 2);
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
// CHECK-NEXT:     FuncDecl <5:5> call: int (int (*)(int, int), int, int) definition
// CHECK-NEXT:       Param <5:16> p: int (*)(int, int)
// CHECK-NEXT:       Param <5:34> a: int
// CHECK-NEXT:       Param <5:41> b: int
// CHECK-NEXT:       CompoundStmt <5:44>
// CHECK-NEXT:         ReturnStmt <6:3>
// CHECK-NEXT:           FuncCallExpr <6:10> int
// CHECK-NEXT:             IdExpr <6:10> p: int (*)(int, int)
// CHECK-NEXT:             IdExpr <6:12> a: int
// CHECK-NEXT:             IdExpr <6:15> b: int
// CHECK-NEXT:   ExternDecl <10:1>
// CHECK-NEXT:     FuncDecl <10:5> call_decay: int (int (*)(int, int), int, int) definition
// CHECK-NEXT:       Param <10:20> p: int (*)(int, int)
// CHECK-NEXT:       Param <10:37> a: int
// CHECK-NEXT:       Param <10:44> b: int
// CHECK-NEXT:       CompoundStmt <10:47>
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           IntConstExpr <12:10> 0: int
// CHECK-NEXT:   ExternDecl <15:1>
// CHECK-NEXT:     FuncDecl <15:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <15:12>
// CHECK-NEXT:         DeclStmt <16:3>
// CHECK-NEXT:           VarDecl <16:9> c: int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:             CastExpr <16:43> int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:               IdExpr <16:43> call: int (int (*)(int, int), int, int)
// CHECK-NEXT:         ExprStmt <17:3>
// CHECK-NEXT:           FuncCallExpr <17:3> int
// CHECK-NEXT:             IdExpr <17:3> c: int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:             CastExpr <17:5> int (*)(int, int)
// CHECK-NEXT:               IdExpr <17:5> add: int (int, int)
// CHECK-NEXT:             IntConstExpr <17:10> 1: int
// CHECK-NEXT:             IntConstExpr <17:13> 2: int
// CHECK-NEXT:         ExprStmt <18:3>
// CHECK-NEXT:           SimpleAssignmentExpr <18:5> int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:             IdExpr <18:3> c: int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:             CastExpr <18:7> int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:               IdExpr <18:7> call_decay: int (int (*)(int, int), int, int)
// CHECK-NEXT:         ExprStmt <19:3>
// CHECK-NEXT:           FuncCallExpr <19:3> int
// CHECK-NEXT:             IdExpr <19:3> c: int (*)(int (*)(int, int), int, int)
// CHECK-NEXT:             CastExpr <19:5> int (*)(int, int)
// CHECK-NEXT:               IdExpr <19:5> add: int (int, int)
// CHECK-NEXT:             IntConstExpr <19:10> 1: int
// CHECK-NEXT:             IntConstExpr <19:13> 2: int
// CHECK-NEXT:         ReturnStmt <20:3>
// CHECK-NEXT:           IntConstExpr <20:10> 0: int
// CHECK-EMPTY:
