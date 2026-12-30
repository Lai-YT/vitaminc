int main() {
  int a = 4;
  int b = a == 4 ? 2 : 3;

  void* vp;
  int* p;
  0 ? vp : p;
  0 ? p : vp;
  0 ? vp : 0;
  0 ? 0 : vp;
  0 ? vp : (int*)0;
  0 ? (int*)0 : vp;
  0 ? p : 0;
  0 ? 0 : p;
  0 ? p : (void*)0;
  0 ? (void*)0 : p;
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> a: int
// CHECK-NEXT:             IntConstExpr <2:11> 4: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> b: int
// CHECK-NEXT:             CondExpr <3:18> int
// CHECK-NEXT:               BinaryExpr <3:13> int ==
// CHECK-NEXT:                 IdExpr <3:11> a: int
// CHECK-NEXT:                 IntConstExpr <3:16> 4: int
// CHECK-NEXT:               IntConstExpr <3:20> 2: int
// CHECK-NEXT:               IntConstExpr <3:24> 3: int
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:9> vp: void*
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:8> p: int*
// CHECK-NEXT:         ExprStmt <7:3>
// CHECK-NEXT:           CondExpr <7:5> void*
// CHECK-NEXT:             IntConstExpr <7:3> 0: int
// CHECK-NEXT:             IdExpr <7:7> vp: void*
// CHECK-NEXT:             CastExpr <7:12> void*
// CHECK-NEXT:               IdExpr <7:12> p: int*
// CHECK-NEXT:         ExprStmt <8:3>
// CHECK-NEXT:           CondExpr <8:5> void*
// CHECK-NEXT:             IntConstExpr <8:3> 0: int
// CHECK-NEXT:             CastExpr <8:7> void*
// CHECK-NEXT:               IdExpr <8:7> p: int*
// CHECK-NEXT:             IdExpr <8:11> vp: void*
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           CondExpr <9:5> void*
// CHECK-NEXT:             IntConstExpr <9:3> 0: int
// CHECK-NEXT:             IdExpr <9:7> vp: void*
// CHECK-NEXT:             CastExpr <9:12> void*
// CHECK-NEXT:               IntConstExpr <9:12> 0: int
// CHECK-NEXT:         ExprStmt <10:3>
// CHECK-NEXT:           CondExpr <10:5> void*
// CHECK-NEXT:             IntConstExpr <10:3> 0: int
// CHECK-NEXT:             CastExpr <10:7> void*
// CHECK-NEXT:               IntConstExpr <10:7> 0: int
// CHECK-NEXT:             IdExpr <10:11> vp: void*
// CHECK-NEXT:         ExprStmt <11:3>
// CHECK-NEXT:           CondExpr <11:5> void*
// CHECK-NEXT:             IntConstExpr <11:3> 0: int
// CHECK-NEXT:             IdExpr <11:7> vp: void*
// CHECK-NEXT:             CastExpr <11:12> void*
// CHECK-NEXT:               CastExpr <11:12> int*
// CHECK-NEXT:                 IntConstExpr <11:18> 0: int
// CHECK-NEXT:         ExprStmt <12:3>
// CHECK-NEXT:           CondExpr <12:5> void*
// CHECK-NEXT:             IntConstExpr <12:3> 0: int
// CHECK-NEXT:             CastExpr <12:7> void*
// CHECK-NEXT:               CastExpr <12:7> int*
// CHECK-NEXT:                 IntConstExpr <12:13> 0: int
// CHECK-NEXT:             IdExpr <12:17> vp: void*
// CHECK-NEXT:         ExprStmt <13:3>
// CHECK-NEXT:           CondExpr <13:5> int*
// CHECK-NEXT:             IntConstExpr <13:3> 0: int
// CHECK-NEXT:             IdExpr <13:7> p: int*
// CHECK-NEXT:             CastExpr <13:11> int*
// CHECK-NEXT:               IntConstExpr <13:11> 0: int
// CHECK-NEXT:         ExprStmt <14:3>
// CHECK-NEXT:           CondExpr <14:5> int*
// CHECK-NEXT:             IntConstExpr <14:3> 0: int
// CHECK-NEXT:             CastExpr <14:7> int*
// CHECK-NEXT:               IntConstExpr <14:7> 0: int
// CHECK-NEXT:             IdExpr <14:11> p: int*
// CHECK-NEXT:         ExprStmt <15:3>
// CHECK-NEXT:           CondExpr <15:5> int*
// CHECK-NEXT:             IntConstExpr <15:3> 0: int
// CHECK-NEXT:             IdExpr <15:7> p: int*
// CHECK-NEXT:             CastExpr <15:11> int*
// CHECK-NEXT:               CastExpr <15:11> void*
// CHECK-NEXT:                 IntConstExpr <15:18> 0: int
// CHECK-NEXT:         ExprStmt <16:3>
// CHECK-NEXT:           CondExpr <16:5> int*
// CHECK-NEXT:             IntConstExpr <16:3> 0: int
// CHECK-NEXT:             CastExpr <16:7> int*
// CHECK-NEXT:               CastExpr <16:7> void*
// CHECK-NEXT:                 IntConstExpr <16:14> 0: int
// CHECK-NEXT:             IdExpr <16:18> p: int*
// CHECK-NEXT:         ReturnStmt <17:3>
// CHECK-NEXT:           IntConstExpr <17:10> 0: int
// CHECK-EMPTY:
