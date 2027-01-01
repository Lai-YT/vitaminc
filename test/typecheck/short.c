int main(void) {
  short a = -1;
  signed short b = 2;
  unsigned short c = 65535;
  unsigned short int d = 3;
  short int e = 4;
  int sum = a + b + e;
  int promoted = c + d;
  return sum + promoted;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:16>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:9> a: short
// CHECK-NEXT:             CastExpr <2:13> short
// CHECK-NEXT:               UnaryExpr <2:13> int -
// CHECK-NEXT:                 IntConstExpr <2:14> 1: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:16> b: short
// CHECK-NEXT:             CastExpr <3:20> short
// CHECK-NEXT:               IntConstExpr <3:20> 2: int
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:18> c: unsigned short
// CHECK-NEXT:             CastExpr <4:22> unsigned short
// CHECK-NEXT:               IntConstExpr <4:22> 65535: int
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:22> d: unsigned short
// CHECK-NEXT:             CastExpr <5:26> unsigned short
// CHECK-NEXT:               IntConstExpr <5:26> 3: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:13> e: short
// CHECK-NEXT:             CastExpr <6:17> short
// CHECK-NEXT:               IntConstExpr <6:17> 4: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> sum: int
// CHECK-NEXT:             BinaryExpr <7:19> int +
// CHECK-NEXT:               BinaryExpr <7:15> int +
// CHECK-NEXT:                 CastExpr <7:13> int
// CHECK-NEXT:                   IdExpr <7:13> a: short
// CHECK-NEXT:                 CastExpr <7:17> int
// CHECK-NEXT:                   IdExpr <7:17> b: short
// CHECK-NEXT:               CastExpr <7:21> int
// CHECK-NEXT:                 IdExpr <7:21> e: short
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> promoted: int
// CHECK-NEXT:             BinaryExpr <8:20> int +
// CHECK-NEXT:               CastExpr <8:18> int
// CHECK-NEXT:                 IdExpr <8:18> c: unsigned short
// CHECK-NEXT:               CastExpr <8:22> int
// CHECK-NEXT:                 IdExpr <8:22> d: unsigned short
// CHECK-NEXT:         ReturnStmt <9:3>
// CHECK-NEXT:           BinaryExpr <9:14> int +
// CHECK-NEXT:             IdExpr <9:10> sum: int
// CHECK-NEXT:             IdExpr <9:16> promoted: int
// CHECK-EMPTY:
