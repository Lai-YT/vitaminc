int constant_five(void) {
  return 5;
}

int sum3(int a, int b, int c) {
  return a + b + c;
}

int variadic(int a, int b, ...) {
  return a + b;
}

int main() {
  int base = constant_five();
  int total = sum3(base, 2, 3);
  return variadic(total, 4, 5);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> constant_five: int () definition
// CHECK-NEXT:       CompoundStmt <1:25>
// CHECK-NEXT:         ReturnStmt <2:3>
// CHECK-NEXT:           IntConstExpr <2:10> 5: int
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:5> sum3: int (int, int, int) definition
// CHECK-NEXT:       Param <5:14> a: int
// CHECK-NEXT:       Param <5:21> b: int
// CHECK-NEXT:       Param <5:28> c: int
// CHECK-NEXT:       CompoundStmt <5:31>
// CHECK-NEXT:         ReturnStmt <6:3>
// CHECK-NEXT:           BinaryExpr <6:16> int +
// CHECK-NEXT:             BinaryExpr <6:12> int +
// CHECK-NEXT:               IdExpr <6:10> a: int
// CHECK-NEXT:               IdExpr <6:14> b: int
// CHECK-NEXT:             IdExpr <6:18> c: int
// CHECK-NEXT:   ExternDecl <9:1>
// CHECK-NEXT:     FuncDecl <9:5> variadic: int (int, int, ...) definition
// CHECK-NEXT:       Param <9:18> a: int
// CHECK-NEXT:       Param <9:25> b: int
// CHECK-NEXT:       CompoundStmt <9:33>
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           BinaryExpr <10:12> int +
// CHECK-NEXT:             IdExpr <10:10> a: int
// CHECK-NEXT:             IdExpr <10:14> b: int
// CHECK-NEXT:   ExternDecl <13:1>
// CHECK-NEXT:     FuncDecl <13:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <13:12>
// CHECK-NEXT:         DeclStmt <14:3>
// CHECK-NEXT:           VarDecl <14:7> base: int
// CHECK-NEXT:             FuncCallExpr <14:14> int
// CHECK-NEXT:               CastExpr <14:14> int (*)()
// CHECK-NEXT:                 IdExpr <14:14> constant_five: int ()
// CHECK-NEXT:         DeclStmt <15:3>
// CHECK-NEXT:           VarDecl <15:7> total: int
// CHECK-NEXT:             FuncCallExpr <15:15> int
// CHECK-NEXT:               CastExpr <15:15> int (*)(int, int, int)
// CHECK-NEXT:                 IdExpr <15:15> sum3: int (int, int, int)
// CHECK-NEXT:               IdExpr <15:20> base: int
// CHECK-NEXT:               IntConstExpr <15:26> 2: int
// CHECK-NEXT:               IntConstExpr <15:29> 3: int
// CHECK-NEXT:         ReturnStmt <16:3>
// CHECK-NEXT:           FuncCallExpr <16:10> int
// CHECK-NEXT:             CastExpr <16:10> int (*)(int, int, ...)
// CHECK-NEXT:               IdExpr <16:10> variadic: int (int, int, ...)
// CHECK-NEXT:             IdExpr <16:19> total: int
// CHECK-NEXT:             IntConstExpr <16:26> 4: int
// CHECK-NEXT:             IntConstExpr <16:29> 5: int
// CHECK-EMPTY:
