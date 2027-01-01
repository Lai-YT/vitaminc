union Value {
  int i;
  char c;
};

int main() {
  union Value src = {42};
  union Value dst = src;
  return dst.i;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:7> union Value definition
// CHECK-NEXT:         FieldDecl <2:7> i: int
// CHECK-NEXT:         FieldDecl <3:8> c: char
// CHECK-NEXT:   ExternDecl <6:1>
// CHECK-NEXT:     FuncDecl <6:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <6:12>
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:15> src: union Value
// CHECK-NEXT:             InitListExpr <7:21> union Value
// CHECK-NEXT:               IntConstExpr <7:22> 42: int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:15> dst: union Value
// CHECK-NEXT:             IdExpr <8:21> src: union Value
// CHECK-NEXT:         ReturnStmt <9:3>
// CHECK-NEXT:           RecordMemExpr <9:10> .i: int
// CHECK-NEXT:             IdExpr <9:10> dst: union Value
// CHECK-EMPTY:
