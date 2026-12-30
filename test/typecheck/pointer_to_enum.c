enum Bool {
  TRUE = 0,
  FALSE = 1,
};

int main() {
  enum Bool b;
  enum Bool* bp;
  bp = &b;
  *bp = TRUE;

  enum /* unnamed */ {
    CIRCLE = 0,
    SQUARE = 1,
  }* p ;

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       EnumDecl <1:6> enum Bool
// CHECK-NEXT:         EnumConstDecl <2:3> TRUE: int
// CHECK-NEXT:           IntConstExpr <2:10> 0: int
// CHECK-NEXT:         EnumConstDecl <3:3> FALSE: int
// CHECK-NEXT:           IntConstExpr <3:11> 1: int
// CHECK-NEXT:   ExternDecl <6:1>
// CHECK-NEXT:     FuncDecl <6:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <6:12>
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:13> b: enum Bool
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:14> bp: enum Bool*
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           SimpleAssignmentExpr <9:6> enum Bool*
// CHECK-NEXT:             IdExpr <9:3> bp: enum Bool*
// CHECK-NEXT:             UnaryExpr <9:8> enum Bool* &
// CHECK-NEXT:               IdExpr <9:9> b: enum Bool
// CHECK-NEXT:         ExprStmt <10:3>
// CHECK-NEXT:           SimpleAssignmentExpr <10:7> enum Bool
// CHECK-NEXT:             UnaryExpr <10:3> enum Bool *
// CHECK-NEXT:               IdExpr <10:4> bp: enum Bool*
// CHECK-NEXT:             IdExpr <10:9> TRUE: int
// CHECK-NEXT:               IntConstExpr <10:9> 0: int
// CHECK-NEXT:         DeclStmt <12:3>
// CHECK-NEXT:           EnumDecl <12:7> enum (unnamed)
// CHECK-NEXT:             EnumConstDecl <13:5> CIRCLE: int
// CHECK-NEXT:               IntConstExpr <13:14> 0: int
// CHECK-NEXT:             EnumConstDecl <14:5> SQUARE: int
// CHECK-NEXT:               IntConstExpr <14:14> 1: int
// CHECK-NEXT:           VarDecl <15:6> p: enum (unnamed)*
// CHECK-NEXT:         ReturnStmt <17:3>
// CHECK-NEXT:           IntConstExpr <17:10> 0: int
// CHECK-EMPTY:
