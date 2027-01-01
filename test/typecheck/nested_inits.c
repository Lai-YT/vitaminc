int main() {
  struct S {
    int x, y;
  };
  struct T {
    struct S s;
    int z;
  } t = {{{1}, 2}, 3};
  int a[1][1] = {{1}};
  struct S as[2] = {{1, 2}, {3, 4}};
  union {
    int x;
    int* p;
  } au[2] = {{1, 2}, {3, 4}};
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           RecordDecl <2:10> struct S definition
// CHECK-NEXT:             FieldDecl <3:9> x: int
// CHECK-NEXT:             FieldDecl <3:12> y: int
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           RecordDecl <5:10> struct T definition
// CHECK-NEXT:             FieldDecl <6:14> s: struct S
// CHECK-NEXT:             FieldDecl <7:9> z: int
// CHECK-NEXT:           VarDecl <8:5> t: struct T
// CHECK-NEXT:             InitListExpr <8:9> struct T
// CHECK-NEXT:               InitListExpr <8:10> struct S
// CHECK-NEXT:                 InitListExpr <8:11> int
// CHECK-NEXT:                   IntConstExpr <8:12> 1: int
// CHECK-NEXT:                 IntConstExpr <8:16> 2: int
// CHECK-NEXT:               IntConstExpr <8:20> 3: int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:7> a: int[1][1]
// CHECK-NEXT:             InitListExpr <9:17> int[1][1]
// CHECK-NEXT:               InitListExpr <9:18> int[1]
// CHECK-NEXT:                 IntConstExpr <9:19> 1: int
// CHECK-NEXT:         DeclStmt <10:3>
// CHECK-NEXT:           VarDecl <10:12> as: struct S[2]
// CHECK-NEXT:             InitListExpr <10:20> struct S[2]
// CHECK-NEXT:               InitListExpr <10:21> struct S
// CHECK-NEXT:                 IntConstExpr <10:22> 1: int
// CHECK-NEXT:                 IntConstExpr <10:25> 2: int
// CHECK-NEXT:               InitListExpr <10:29> struct S
// CHECK-NEXT:                 IntConstExpr <10:30> 3: int
// CHECK-NEXT:                 IntConstExpr <10:33> 4: int
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           RecordDecl <11:8> union (unnamed) definition
// CHECK-NEXT:             FieldDecl <12:9> x: int
// CHECK-NEXT:             FieldDecl <13:10> p: int*
// CHECK-NEXT:           VarDecl <14:5> au: union (unnamed)[2]
// CHECK-NEXT:             InitListExpr <14:13> union (unnamed)[2]
// CHECK-NEXT:               InitListExpr <14:14> union (unnamed)
// CHECK-NEXT:                 IntConstExpr <14:15> 1: int
// CHECK-NEXT:                 IntConstExpr <14:18> 2: int
// CHECK-NEXT:               InitListExpr <14:22> union (unnamed)
// CHECK-NEXT:                 IntConstExpr <14:23> 3: int
// CHECK-NEXT:                 IntConstExpr <14:26> 4: int
// CHECK-NEXT:         ReturnStmt <15:3>
// CHECK-NEXT:           IntConstExpr <15:10> 0: int
// CHECK-EMPTY:
