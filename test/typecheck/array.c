int main() {
  int a[3];

  a[0] = 1;
  a[1] = 2;
  a[2] = a[1] + 1;

  int b = 0, c[4] = {1, b = 2, 3, 4};

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int[3]
// CHECK-NEXT:         ExprStmt <4:3>
// CHECK-NEXT:           SimpleAssignmentExpr <4:8> int
// CHECK-NEXT:             ArrSubExpr <4:3> int
// CHECK-NEXT:               CastExpr <4:3> int*
// CHECK-NEXT:                 IdExpr <4:3> a: int[3]
// CHECK-NEXT:               IntConstExpr <4:5> 0: int
// CHECK-NEXT:             IntConstExpr <4:10> 1: int
// CHECK-NEXT:         ExprStmt <5:3>
// CHECK-NEXT:           SimpleAssignmentExpr <5:8> int
// CHECK-NEXT:             ArrSubExpr <5:3> int
// CHECK-NEXT:               CastExpr <5:3> int*
// CHECK-NEXT:                 IdExpr <5:3> a: int[3]
// CHECK-NEXT:               IntConstExpr <5:5> 1: int
// CHECK-NEXT:             IntConstExpr <5:10> 2: int
// CHECK-NEXT:         ExprStmt <6:3>
// CHECK-NEXT:           SimpleAssignmentExpr <6:8> int
// CHECK-NEXT:             ArrSubExpr <6:3> int
// CHECK-NEXT:               CastExpr <6:3> int*
// CHECK-NEXT:                 IdExpr <6:3> a: int[3]
// CHECK-NEXT:               IntConstExpr <6:5> 2: int
// CHECK-NEXT:             BinaryExpr <6:15> int +
// CHECK-NEXT:               ArrSubExpr <6:10> int
// CHECK-NEXT:                 CastExpr <6:10> int*
// CHECK-NEXT:                   IdExpr <6:10> a: int[3]
// CHECK-NEXT:                 IntConstExpr <6:12> 1: int
// CHECK-NEXT:               IntConstExpr <6:17> 1: int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> b: int
// CHECK-NEXT:             IntConstExpr <8:11> 0: int
// CHECK-NEXT:           VarDecl <8:14> c: int[4]
// CHECK-NEXT:             InitListExpr <8:21> int[4]
// CHECK-NEXT:               IntConstExpr <8:22> 1: int
// CHECK-NEXT:               SimpleAssignmentExpr <8:27> int
// CHECK-NEXT:                 IdExpr <8:25> b: int
// CHECK-NEXT:                 IntConstExpr <8:29> 2: int
// CHECK-NEXT:               IntConstExpr <8:32> 3: int
// CHECK-NEXT:               IntConstExpr <8:35> 4: int
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           IntConstExpr <10:10> 0: int
// CHECK-EMPTY:
