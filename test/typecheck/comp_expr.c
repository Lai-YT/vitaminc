int main() {
  int a = 1;
  int b = 2;
  int r1 = a > b;
  int r2 = a < b;
  int r3 = a >= b;
  int r4 = a <= b;
  int r5 = a == b;
  int r6 = a != b;
  return r1 + r2 + r3 + r4 + r5 + r6;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int
// CHECK-NEXT:             IntConstExpr <2:11> 1: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> b: int
// CHECK-NEXT:             IntConstExpr <3:11> 2: int
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:7> r1: int
// CHECK-NEXT:             BinaryExpr <4:14> int >
// CHECK-NEXT:               IdExpr <4:12> a: int
// CHECK-NEXT:               IdExpr <4:16> b: int
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:7> r2: int
// CHECK-NEXT:             BinaryExpr <5:14> int <
// CHECK-NEXT:               IdExpr <5:12> a: int
// CHECK-NEXT:               IdExpr <5:16> b: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> r3: int
// CHECK-NEXT:             BinaryExpr <6:14> int >=
// CHECK-NEXT:               IdExpr <6:12> a: int
// CHECK-NEXT:               IdExpr <6:17> b: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> r4: int
// CHECK-NEXT:             BinaryExpr <7:14> int <=
// CHECK-NEXT:               IdExpr <7:12> a: int
// CHECK-NEXT:               IdExpr <7:17> b: int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> r5: int
// CHECK-NEXT:             BinaryExpr <8:14> int ==
// CHECK-NEXT:               IdExpr <8:12> a: int
// CHECK-NEXT:               IdExpr <8:17> b: int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:7> r6: int
// CHECK-NEXT:             BinaryExpr <9:14> int !=
// CHECK-NEXT:               IdExpr <9:12> a: int
// CHECK-NEXT:               IdExpr <9:17> b: int
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           BinaryExpr <10:33> int +
// CHECK-NEXT:             BinaryExpr <10:28> int +
// CHECK-NEXT:               BinaryExpr <10:23> int +
// CHECK-NEXT:                 BinaryExpr <10:18> int +
// CHECK-NEXT:                   BinaryExpr <10:13> int +
// CHECK-NEXT:                     IdExpr <10:10> r1: int
// CHECK-NEXT:                     IdExpr <10:15> r2: int
// CHECK-NEXT:                   IdExpr <10:20> r3: int
// CHECK-NEXT:                 IdExpr <10:25> r4: int
// CHECK-NEXT:               IdExpr <10:30> r5: int
// CHECK-NEXT:             IdExpr <10:35> r6: int
// CHECK-EMPTY:
