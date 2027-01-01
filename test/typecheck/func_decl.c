int add(int, int);
int add(int a, int b);

int main() {
  return add(1, 2);
}

int add(int a, int b) {
  return a + b;
}

struct S {
  int x;
} foo();

struct S foo() {
  struct S s;
  return s;
}

int vla(int n, int arr[sizeof(n)]);

int* ret_null() {
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       FuncDecl <1:5> add: int (int, int)
// CHECK-NEXT:         Param <1:9> : int
// CHECK-NEXT:         Param <1:14> : int
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:       FuncDecl <2:5> add: int (int, int)
// CHECK-NEXT:         Param <2:13> a: int
// CHECK-NEXT:         Param <2:20> b: int
// CHECK-NEXT:   ExternDecl <4:1>
// CHECK-NEXT:     FuncDecl <4:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <4:12>
// CHECK-NEXT:         ReturnStmt <5:3>
// CHECK-NEXT:           FuncCallExpr <5:10> int
// CHECK-NEXT:             CastExpr <5:10> int (*)(int, int)
// CHECK-NEXT:               IdExpr <5:10> add: int (int, int)
// CHECK-NEXT:             IntConstExpr <5:14> 1: int
// CHECK-NEXT:             IntConstExpr <5:17> 2: int
// CHECK-NEXT:   ExternDecl <8:1>
// CHECK-NEXT:     FuncDecl <8:5> add: int (int, int) definition
// CHECK-NEXT:       Param <8:13> a: int
// CHECK-NEXT:       Param <8:20> b: int
// CHECK-NEXT:       CompoundStmt <8:23>
// CHECK-NEXT:         ReturnStmt <9:3>
// CHECK-NEXT:           BinaryExpr <9:12> int +
// CHECK-NEXT:             IdExpr <9:10> a: int
// CHECK-NEXT:             IdExpr <9:14> b: int
// CHECK-NEXT:   ExternDecl <12:1>
// CHECK-NEXT:     DeclStmt <12:1>
// CHECK-NEXT:       RecordDecl <12:8> struct S definition
// CHECK-NEXT:         FieldDecl <13:7> x: int
// CHECK-NEXT:       FuncDecl <14:3> foo: struct S ()
// CHECK-NEXT:   ExternDecl <16:1>
// CHECK-NEXT:     FuncDecl <16:10> foo: struct S () definition
// CHECK-NEXT:       CompoundStmt <16:16>
// CHECK-NEXT:         DeclStmt <17:3>
// CHECK-NEXT:           VarDecl <17:12> s: struct S
// CHECK-NEXT:         ReturnStmt <18:3>
// CHECK-NEXT:           IdExpr <18:10> s: struct S
// CHECK-NEXT:   ExternDecl <21:1>
// CHECK-NEXT:     DeclStmt <21:1>
// CHECK-NEXT:       FuncDecl <21:5> vla: int (int, int*)
// CHECK-NEXT:         Param <21:13> n: int
// CHECK-NEXT:         Param <21:20> arr: int*
// CHECK-NEXT:  ExternDecl <23:1>
// CHECK-NEXT:    FuncDecl <23:6> ret_null: int* () definition
// CHECK-NEXT:      CompoundStmt <23:17>
// CHECK-NEXT:        ReturnStmt <24:3>
// CHECK-NEXT:          CastExpr <24:10> int*
// CHECK-NEXT:            IntConstExpr <24:10> 0: int
// CHECK-EMPTY:
