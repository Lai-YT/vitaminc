struct S;

struct S {
  int member;
};

int main() {
  struct S s;
  s.member = 1;
  return 0;
}

struct S;

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct S
// CHECK-NEXT:   ExternDecl <3:1>
// CHECK-NEXT:     DeclStmt <3:1>
// CHECK-NEXT:       RecordDecl <3:8> struct S definition
// CHECK-NEXT:         FieldDecl <4:7> member: int
// CHECK-NEXT:   ExternDecl <7:1>
// CHECK-NEXT:     FuncDecl <7:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <7:12>
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:12> s: struct S
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           SimpleAssignmentExpr <9:12> int
// CHECK-NEXT:             RecordMemExpr <9:3> .member: int
// CHECK-NEXT:               IdExpr <9:3> s: struct S
// CHECK-NEXT:             IntConstExpr <9:14> 1: int
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           IntConstExpr <10:10> 0: int
// CHECK-NEXT:   ExternDecl <13:1>
// CHECK-NEXT:     DeclStmt <13:1>
// CHECK-NEXT:       RecordDecl <13:8> struct S
// CHECK-EMPTY:
