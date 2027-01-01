struct S {
  int member;
};

int main() {
  struct S source = {42};
  struct S copy1 = source;
  return copy1.member;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct S definition
// CHECK-NEXT:         FieldDecl <2:7> member: int
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <5:12>
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:12> source: struct S
// CHECK-NEXT:             InitListExpr <6:21> struct S
// CHECK-NEXT:               IntConstExpr <6:22> 42: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:12> copy1: struct S
// CHECK-NEXT:             IdExpr <7:20> source: struct S
// CHECK-NEXT:         ReturnStmt <8:3>
// CHECK-NEXT:           RecordMemExpr <8:10> .member: int
// CHECK-NEXT:             IdExpr <8:10> copy1: struct S
// CHECK-EMPTY:
