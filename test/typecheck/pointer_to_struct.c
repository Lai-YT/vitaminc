struct S {
  int x, y;
};

int main() {
  struct S s;
  struct S* sp;
  sp = &s;
  sp->x = 1;
  sp->y = 2;

  struct /* unnamed */ {
    int u, v;
  }* p;

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct S definition
// CHECK-NEXT:         FieldDecl <2:7> x: int
// CHECK-NEXT:         FieldDecl <2:10> y: int
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <5:12>
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:12> s: struct S
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:13> sp: struct S*
// CHECK-NEXT:         ExprStmt <8:3>
// CHECK-NEXT:           SimpleAssignmentExpr <8:6> struct S*
// CHECK-NEXT:             IdExpr <8:3> sp: struct S*
// CHECK-NEXT:             UnaryExpr <8:8> struct S* &
// CHECK-NEXT:               IdExpr <8:9> s: struct S
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           SimpleAssignmentExpr <9:9> int
// CHECK-NEXT:             RecordMemExpr <9:3> ->x: int
// CHECK-NEXT:               IdExpr <9:3> sp: struct S*
// CHECK-NEXT:             IntConstExpr <9:11> 1: int
// CHECK-NEXT:         ExprStmt <10:3>
// CHECK-NEXT:           SimpleAssignmentExpr <10:9> int
// CHECK-NEXT:             RecordMemExpr <10:3> ->y: int
// CHECK-NEXT:               IdExpr <10:3> sp: struct S*
// CHECK-NEXT:             IntConstExpr <10:11> 2: int
// CHECK-NEXT:         DeclStmt <12:3>
// CHECK-NEXT:           RecordDecl <12:9> struct (unnamed) definition
// CHECK-NEXT:             FieldDecl <13:9> u: int
// CHECK-NEXT:             FieldDecl <13:12> v: int
// CHECK-NEXT:           VarDecl <14:6> p: struct (unnamed)*
// CHECK-NEXT:         ReturnStmt <16:3>
// CHECK-NEXT:           IntConstExpr <16:10> 0: int
// CHECK-EMPTY:
