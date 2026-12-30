int main() {
  int k = 0;
  for (int i = 0; i < 5; i = i + 1) {
    for (int j = 0; j < 5; j = j + 1) {
      k = k + 1;
    }
  }

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> k: int
// CHECK-NEXT:             IntConstExpr <2:11> 0: int
// CHECK-NEXT:         ForStmt <3:3>
// CHECK-NEXT:           LoopInit <3:8>
// CHECK-NEXT:             DeclStmt <3:8>
// CHECK-NEXT:               VarDecl <3:12> i: int
// CHECK-NEXT:                 IntConstExpr <3:16> 0: int
// CHECK-NEXT:           BinaryExpr <3:21> int <
// CHECK-NEXT:             IdExpr <3:19> i: int
// CHECK-NEXT:             IntConstExpr <3:23> 5: int
// CHECK-NEXT:           SimpleAssignmentExpr <3:28> int
// CHECK-NEXT:             IdExpr <3:26> i: int
// CHECK-NEXT:             BinaryExpr <3:32> int +
// CHECK-NEXT:               IdExpr <3:30> i: int
// CHECK-NEXT:               IntConstExpr <3:34> 1: int
// CHECK-NEXT:           CompoundStmt <3:37>
// CHECK-NEXT:             ForStmt <4:5>
// CHECK-NEXT:               LoopInit <4:10>
// CHECK-NEXT:                 DeclStmt <4:10>
// CHECK-NEXT:                   VarDecl <4:14> j: int
// CHECK-NEXT:                     IntConstExpr <4:18> 0: int
// CHECK-NEXT:               BinaryExpr <4:23> int <
// CHECK-NEXT:                 IdExpr <4:21> j: int
// CHECK-NEXT:                 IntConstExpr <4:25> 5: int
// CHECK-NEXT:               SimpleAssignmentExpr <4:30> int
// CHECK-NEXT:                 IdExpr <4:28> j: int
// CHECK-NEXT:                 BinaryExpr <4:34> int +
// CHECK-NEXT:                   IdExpr <4:32> j: int
// CHECK-NEXT:                   IntConstExpr <4:36> 1: int
// CHECK-NEXT:               CompoundStmt <4:39>
// CHECK-NEXT:                 ExprStmt <5:7>
// CHECK-NEXT:                   SimpleAssignmentExpr <5:9> int
// CHECK-NEXT:                     IdExpr <5:7> k: int
// CHECK-NEXT:                     BinaryExpr <5:13> int +
// CHECK-NEXT:                       IdExpr <5:11> k: int
// CHECK-NEXT:                       IntConstExpr <5:15> 1: int
// CHECK-NEXT:         ReturnStmt <9:3>
// CHECK-NEXT:           IntConstExpr <9:10> 0: int
// CHECK-EMPTY:
