int main() {
  for (;;)
    break;

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         ForStmt <2:3>
// CHECK-NEXT:           LoopInit <2:8>
// CHECK-NEXT:             NullStmt <2:8>
// CHECK-NEXT:           NullStmt <2:9>
// CHECK-NEXT:           NullStmt <2:10>
// CHECK-NEXT:           BreakStmt <3:5>
// CHECK-NEXT:         ReturnStmt <5:3>
// CHECK-NEXT:           IntConstExpr <5:10> 0: int
// CHECK-EMPTY:
