int main() {
  char c = 10;
  int p1 = +c;
  int p2 = -c;
  int p3 = ~c;
  int p4 = c << 1;
  return p1 + p2 + p3 + p4;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:8> c: char
// CHECK-NEXT:             CastExpr <2:12> char
// CHECK-NEXT:               IntConstExpr <2:12> 10: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> p1: int
// CHECK-NEXT:             UnaryExpr <3:12> int +
// CHECK-NEXT:               CastExpr <3:13> int
// CHECK-NEXT:                 IdExpr <3:13> c: char
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:7> p2: int
// CHECK-NEXT:             UnaryExpr <4:12> int -
// CHECK-NEXT:               CastExpr <4:13> int
// CHECK-NEXT:                 IdExpr <4:13> c: char
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:7> p3: int
// CHECK-NEXT:             UnaryExpr <5:12> int ~
// CHECK-NEXT:               CastExpr <5:13> int
// CHECK-NEXT:                 IdExpr <5:13> c: char
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> p4: int
// CHECK-NEXT:             BinaryExpr <6:14> int <<
// CHECK-NEXT:               CastExpr <6:12> int
// CHECK-NEXT:                 IdExpr <6:12> c: char
// CHECK-NEXT:               IntConstExpr <6:17> 1: int
// CHECK-NEXT:         ReturnStmt <7:3>
// CHECK-NEXT:           BinaryExpr <7:23> int +
// CHECK-NEXT:             BinaryExpr <7:18> int +
// CHECK-NEXT:               BinaryExpr <7:13> int +
// CHECK-NEXT:                 IdExpr <7:10> p1: int
// CHECK-NEXT:                 IdExpr <7:15> p2: int
// CHECK-NEXT:               IdExpr <7:20> p3: int
// CHECK-NEXT:             IdExpr <7:25> p4: int
// CHECK-EMPTY:
