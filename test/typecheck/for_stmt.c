int main() {
  int sum = 0;
  int i;
  for (i = 0; i < 5; i = i + 1) {
    sum = sum + i;
  }
  for (int a = 0, b = 5; a < b; a = a + 1) {
    sum = sum + a;
  }
  for (;;) {
    break;
  }

  return sum;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> sum: int
// CHECK-NEXT:             IntConstExpr <2:13> 0: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> i: int
// CHECK-NEXT:         ForStmt <4:3>
// CHECK-NEXT:           LoopInit <4:8>
// CHECK-NEXT:             SimpleAssignmentExpr <4:10> int
// CHECK-NEXT:               IdExpr <4:8> i: int
// CHECK-NEXT:               IntConstExpr <4:12> 0: int
// CHECK-NEXT:           BinaryExpr <4:17> int <
// CHECK-NEXT:             IdExpr <4:15> i: int
// CHECK-NEXT:             IntConstExpr <4:19> 5: int
// CHECK-NEXT:           SimpleAssignmentExpr <4:24> int
// CHECK-NEXT:             IdExpr <4:22> i: int
// CHECK-NEXT:             BinaryExpr <4:28> int +
// CHECK-NEXT:               IdExpr <4:26> i: int
// CHECK-NEXT:               IntConstExpr <4:30> 1: int
// CHECK-NEXT:           CompoundStmt <4:33>
// CHECK-NEXT:             ExprStmt <5:5>
// CHECK-NEXT:               SimpleAssignmentExpr <5:9> int
// CHECK-NEXT:                 IdExpr <5:5> sum: int
// CHECK-NEXT:                 BinaryExpr <5:15> int +
// CHECK-NEXT:                   IdExpr <5:11> sum: int
// CHECK-NEXT:                   IdExpr <5:17> i: int
// CHECK-NEXT:         ForStmt <7:3>
// CHECK-NEXT:           LoopInit <7:8>
// CHECK-NEXT:             DeclStmt <7:8>
// CHECK-NEXT:               VarDecl <7:12> a: int
// CHECK-NEXT:                 IntConstExpr <7:16> 0: int
// CHECK-NEXT:               VarDecl <7:19> b: int
// CHECK-NEXT:                 IntConstExpr <7:23> 5: int
// CHECK-NEXT:           BinaryExpr <7:28> int <
// CHECK-NEXT:             IdExpr <7:26> a: int
// CHECK-NEXT:             IdExpr <7:30> b: int
// CHECK-NEXT:           SimpleAssignmentExpr <7:35> int
// CHECK-NEXT:             IdExpr <7:33> a: int
// CHECK-NEXT:             BinaryExpr <7:39> int +
// CHECK-NEXT:               IdExpr <7:37> a: int
// CHECK-NEXT:               IntConstExpr <7:41> 1: int
// CHECK-NEXT:           CompoundStmt <7:44>
// CHECK-NEXT:             ExprStmt <8:5>
// CHECK-NEXT:               SimpleAssignmentExpr <8:9> int
// CHECK-NEXT:                 IdExpr <8:5> sum: int
// CHECK-NEXT:                 BinaryExpr <8:15> int +
// CHECK-NEXT:                   IdExpr <8:11> sum: int
// CHECK-NEXT:                   IdExpr <8:17> a: int
// CHECK-NEXT:         ForStmt <10:3>
// CHECK-NEXT:           LoopInit <10:8>
// CHECK-NEXT:             NullStmt <10:8>
// CHECK-NEXT:           NullStmt <10:9>
// CHECK-NEXT:           NullStmt <10:10>
// CHECK-NEXT:           CompoundStmt <10:12>
// CHECK-NEXT:             BreakStmt <11:5>
// CHECK-NEXT:         ReturnStmt <14:3>
// CHECK-NEXT:           IdExpr <14:10> sum: int
// CHECK-EMPTY:
