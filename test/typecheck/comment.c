// C++ style comment
/* C style comment */

int main(/* C style inline comment */) {  // C++ style inline comment

  // C style in C++ style: /*
  // */

  /* C++ style in C++ style: // */

  /* Multiple lines;
   * nested C style comment is not supported by C99
   */

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <4:1>
// CHECK-NEXT:     FuncDecl <4:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <4:40>
// CHECK-NEXT:         ReturnStmt <15:3>
// CHECK-NEXT:           IntConstExpr <15:10> 0: int
// CHECK-EMPTY:
