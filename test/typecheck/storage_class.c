static int foo() {
  return 1;
}

extern int a;

static struct {
  int x;
} s;

extern int arr[4];

int main(int argc, char* argv[]) {
  extern int bar();
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:12> foo: int () static definition
// CHECK-NEXT:       CompoundStmt <1:18>
// CHECK-NEXT:         ReturnStmt <2:3>
// CHECK-NEXT:           IntConstExpr <2:10> 1: int
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     DeclStmt <5:1>
// CHECK-NEXT:       VarDecl <5:12> a: int extern
// CHECK-NEXT:   ExternDecl <7:1>
// CHECK-NEXT:     DeclStmt <7:1>
// CHECK-NEXT:       RecordDecl <7:14> struct (unnamed) definition
// CHECK-NEXT:         FieldDecl <8:7> x: int
// CHECK-NEXT:       VarDecl <9:3> s: struct (unnamed) static
// CHECK-NEXT:   ExternDecl <11:1>
// CHECK-NEXT:     DeclStmt <11:1>
// CHECK-NEXT:       VarDecl <11:12> arr: int[4] extern
// CHECK-NEXT:   ExternDecl <13:1>
// CHECK-NEXT:     FuncDecl <13:5> main: int (int, char**) definition
// CHECK-NEXT:       Param <13:14> argc: int
// CHECK-NEXT:       Param <13:26> argv: char**
// CHECK-NEXT:       CompoundStmt <13:34>
// CHECK-NEXT:         DeclStmt <14:3>
// CHECK-NEXT:           FuncDecl <14:14> bar: int () extern
// CHECK-NEXT:         ReturnStmt <15:3>
// CHECK-NEXT:           IntConstExpr <15:10> 0: int
// CHECK-EMPTY:
