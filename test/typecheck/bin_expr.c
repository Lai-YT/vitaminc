int main() {
  int x = 10;
  int y = 3;
  int arith = (x + y) * (x - y) / y % 2;
  int bits = (x & y) | (x ^ y) | (1 << 4) | (64 >> 2);
  int logic = (x > 0 && y > 0) || (x == 0);
  return arith + bits + logic;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> x: int
// CHECK-NEXT:             IntConstExpr <2:11> 10: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> y: int
// CHECK-NEXT:             IntConstExpr <3:11> 3: int
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:7> arith: int
// CHECK-NEXT:             BinaryExpr <4:37> int %
// CHECK-NEXT:               BinaryExpr <4:33> int /
// CHECK-NEXT:                 BinaryExpr <4:23> int *
// CHECK-NEXT:                   BinaryExpr <4:18> int +
// CHECK-NEXT:                     IdExpr <4:16> x: int
// CHECK-NEXT:                     IdExpr <4:20> y: int
// CHECK-NEXT:                   BinaryExpr <4:28> int -
// CHECK-NEXT:                     IdExpr <4:26> x: int
// CHECK-NEXT:                     IdExpr <4:30> y: int
// CHECK-NEXT:                 IdExpr <4:35> y: int
// CHECK-NEXT:               IntConstExpr <4:39> 2: int
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:7> bits: int
// CHECK-NEXT:             BinaryExpr <5:43> int |
// CHECK-NEXT:               BinaryExpr <5:32> int |
// CHECK-NEXT:                 BinaryExpr <5:22> int |
// CHECK-NEXT:                   BinaryExpr <5:17> int &
// CHECK-NEXT:                     IdExpr <5:15> x: int
// CHECK-NEXT:                     IdExpr <5:19> y: int
// CHECK-NEXT:                   BinaryExpr <5:27> int ^
// CHECK-NEXT:                     IdExpr <5:25> x: int
// CHECK-NEXT:                     IdExpr <5:29> y: int
// CHECK-NEXT:                 BinaryExpr <5:37> int <<
// CHECK-NEXT:                   IntConstExpr <5:35> 1: int
// CHECK-NEXT:                   IntConstExpr <5:40> 4: int
// CHECK-NEXT:               BinaryExpr <5:49> int >>
// CHECK-NEXT:                 IntConstExpr <5:46> 64: int
// CHECK-NEXT:                 IntConstExpr <5:52> 2: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> logic: int
// CHECK-NEXT:             BinaryExpr <6:32> int ||
// CHECK-NEXT:               BinaryExpr <6:22> int &&
// CHECK-NEXT:                 BinaryExpr <6:18> int >
// CHECK-NEXT:                   IdExpr <6:16> x: int
// CHECK-NEXT:                   IntConstExpr <6:20> 0: int
// CHECK-NEXT:                 BinaryExpr <6:27> int >
// CHECK-NEXT:                   IdExpr <6:25> y: int
// CHECK-NEXT:                   IntConstExpr <6:29> 0: int
// CHECK-NEXT:               BinaryExpr <6:38> int ==
// CHECK-NEXT:                 IdExpr <6:36> x: int
// CHECK-NEXT:                 IntConstExpr <6:41> 0: int
// CHECK-NEXT:         ReturnStmt <7:3>
// CHECK-NEXT:           BinaryExpr <7:23> int +
// CHECK-NEXT:             BinaryExpr <7:16> int +
// CHECK-NEXT:               IdExpr <7:10> arith: int
// CHECK-NEXT:               IdExpr <7:18> bits: int
// CHECK-NEXT:             IdExpr <7:25> logic: int
// CHECK-EMPTY:
