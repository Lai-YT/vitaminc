void do_nothing(void) {
  return;
}

char to_char(int x) {
  return x;
}

int to_int(char c) {
  return c;
}

int main() {
  do_nothing();
  char c = to_char(65);
  return to_int(c);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:6> do_nothing: void () definition
// CHECK-NEXT:       CompoundStmt <1:23>
// CHECK-NEXT:         ReturnStmt <2:3>
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:6> to_char: char (int) definition
// CHECK-NEXT:       Param <5:18> x: int
// CHECK-NEXT:       CompoundStmt <5:21>
// CHECK-NEXT:         ReturnStmt <6:3>
// CHECK-NEXT:           CastExpr <6:10> char
// CHECK-NEXT:             IdExpr <6:10> x: int
// CHECK-NEXT:   ExternDecl <9:1>
// CHECK-NEXT:     FuncDecl <9:5> to_int: int (char) definition
// CHECK-NEXT:       Param <9:17> c: char
// CHECK-NEXT:       CompoundStmt <9:20>
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           CastExpr <10:10> int
// CHECK-NEXT:             IdExpr <10:10> c: char
// CHECK-NEXT:   ExternDecl <13:1>
// CHECK-NEXT:     FuncDecl <13:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <13:12>
// CHECK-NEXT:         ExprStmt <14:3>
// CHECK-NEXT:           FuncCallExpr <14:3> void
// CHECK-NEXT:             CastExpr <14:3> void (*)()
// CHECK-NEXT:               IdExpr <14:3> do_nothing: void ()
// CHECK-NEXT:         DeclStmt <15:3>
// CHECK-NEXT:           VarDecl <15:8> c: char
// CHECK-NEXT:             FuncCallExpr <15:12> char
// CHECK-NEXT:               CastExpr <15:12> char (*)(int)
// CHECK-NEXT:                 IdExpr <15:12> to_char: char (int)
// CHECK-NEXT:               IntConstExpr <15:20> 65: int
// CHECK-NEXT:         ReturnStmt <16:3>
// CHECK-NEXT:           FuncCallExpr <16:10> int
// CHECK-NEXT:             CastExpr <16:10> int (*)(char)
// CHECK-NEXT:               IdExpr <16:10> to_int: int (char)
// CHECK-NEXT:             IdExpr <16:17> c: char
// CHECK-EMPTY:
