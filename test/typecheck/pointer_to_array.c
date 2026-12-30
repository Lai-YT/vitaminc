int (*gap)[10];
int (*gap_incomplete)[];

int main() {
  int (*ap)[10];
  int (*ap_incomplete)[];

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       VarDecl <1:7> gap: int[10]*
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:       VarDecl <2:7> gap_incomplete: int[]*
// CHECK-NEXT:   ExternDecl <4:1>
// CHECK-NEXT:     FuncDecl <4:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <4:12>
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:9> ap: int[10]*
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:9> ap_incomplete: int[]*
// CHECK-NEXT:         ReturnStmt <8:3>
// CHECK-NEXT:           IntConstExpr <8:10> 0: int
// CHECK-EMPTY:
