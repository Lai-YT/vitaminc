int main() {
  int uninit;
  int init = 0;
  int a, b = 1, c, d = init;
  uninit = d;
  int e = e;  // UB but valid
  return a + b + c + uninit;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> uninit: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> init: int
// CHECK-NEXT:             IntConstExpr <3:14> 0: int
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:7> a: int
// CHECK-NEXT:           VarDecl <4:10> b: int
// CHECK-NEXT:             IntConstExpr <4:14> 1: int
// CHECK-NEXT:           VarDecl <4:17> c: int
// CHECK-NEXT:           VarDecl <4:20> d: int
// CHECK-NEXT:             IdExpr <4:24> init: int
// CHECK-NEXT:         ExprStmt <5:3>
// CHECK-NEXT:           SimpleAssignmentExpr <5:10> int
// CHECK-NEXT:             IdExpr <5:3> uninit: int
// CHECK-NEXT:             IdExpr <5:12> d: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> e: int
// CHECK-NEXT:             IdExpr <6:11> e: int
// CHECK-NEXT:         ReturnStmt <7:3>
// CHECK-NEXT:           BinaryExpr <7:20> int +
// CHECK-NEXT:             BinaryExpr <7:16> int +
// CHECK-NEXT:               BinaryExpr <7:12> int +
// CHECK-NEXT:                 IdExpr <7:10> a: int
// CHECK-NEXT:                 IdExpr <7:14> b: int
// CHECK-NEXT:               IdExpr <7:18> c: int
// CHECK-NEXT:             IdExpr <7:22> uninit: int
// CHECK-EMPTY:

