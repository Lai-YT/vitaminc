int add(int** x, int** y) {
  return **x + **y;
}

int main() {
  int a = 3;
  int b = 5;
  int* c = &a;
  int* d = &b;
  return add(&c, &d);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> add: int (int**, int**) definition
// CHECK-NEXT:       Param <1:15> x: int**
// CHECK-NEXT:       Param <1:24> y: int**
// CHECK-NEXT:       CompoundStmt <1:27>
// CHECK-NEXT:         ReturnStmt <2:3>
// CHECK-NEXT:           BinaryExpr <2:14> int +
// CHECK-NEXT:             UnaryExpr <2:10> int *
// CHECK-NEXT:               UnaryExpr <2:11> int* *
// CHECK-NEXT:                 IdExpr <2:12> x: int**
// CHECK-NEXT:             UnaryExpr <2:16> int *
// CHECK-NEXT:               UnaryExpr <2:17> int* *
// CHECK-NEXT:                 IdExpr <2:18> y: int**
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <5:12>
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> a: int
// CHECK-NEXT:             IntConstExpr <6:11> 3: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> b: int
// CHECK-NEXT:             IntConstExpr <7:11> 5: int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:8> c: int*
// CHECK-NEXT:             UnaryExpr <8:12> int* &
// CHECK-NEXT:               IdExpr <8:13> a: int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:8> d: int*
// CHECK-NEXT:             UnaryExpr <9:12> int* &
// CHECK-NEXT:               IdExpr <9:13> b: int
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           FuncCallExpr <10:10> int
// CHECK-NEXT:             CastExpr <10:10> int (*)(int**, int**)
// CHECK-NEXT:               IdExpr <10:10> add: int (int**, int**)
// CHECK-NEXT:             UnaryExpr <10:14> int** &
// CHECK-NEXT:               IdExpr <10:15> c: int*
// CHECK-NEXT:             UnaryExpr <10:18> int** &
// CHECK-NEXT:               IdExpr <10:19> d: int*
// CHECK-EMPTY:
