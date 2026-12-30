int foo(int[2], int(int, int));

int add(int a, int b) {
  return a + b;
}

int main() {
  int arr[4] = {1, 2, 3, 4};
  foo(arr, add);
  return 0;
}

int foo(int* arr, int (*func)(int, int)) {
  return func(func(func(arr[0], arr[1]), arr[2]), arr[3]);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       FuncDecl <1:5> foo: int (int*, int (*)(int, int))
// CHECK-NEXT:         Param <1:9> : int*
// CHECK-NEXT:         Param <1:17> : int (*)(int, int)
// CHECK-NEXT:   ExternDecl <3:1>
// CHECK-NEXT:     FuncDecl <3:5> add: int (int, int) definition
// CHECK-NEXT:       Param <3:13> a: int
// CHECK-NEXT:       Param <3:20> b: int
// CHECK-NEXT:       CompoundStmt <3:23>
// CHECK-NEXT:         ReturnStmt <4:3>
// CHECK-NEXT:           BinaryExpr <4:12> int +
// CHECK-NEXT:             IdExpr <4:10> a: int
// CHECK-NEXT:             IdExpr <4:14> b: int
// CHECK-NEXT:   ExternDecl <7:1>
// CHECK-NEXT:     FuncDecl <7:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <7:12>
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> arr: int[4]
// CHECK-NEXT:             InitListExpr <8:16> int[4]
// CHECK-NEXT:               IntConstExpr <8:17> 1: int
// CHECK-NEXT:               IntConstExpr <8:20> 2: int
// CHECK-NEXT:               IntConstExpr <8:23> 3: int
// CHECK-NEXT:               IntConstExpr <8:26> 4: int
// CHECK-NEXT:         ExprStmt <9:3>
// CHECK-NEXT:           FuncCallExpr <9:3> int
// CHECK-NEXT:             CastExpr <9:3> int (*)(int*, int (*)(int, int))
// CHECK-NEXT:               IdExpr <9:3> foo: int (int*, int (*)(int, int))
// CHECK-NEXT:             CastExpr <9:7> int*
// CHECK-NEXT:               IdExpr <9:7> arr: int[4]
// CHECK-NEXT:             CastExpr <9:12> int (*)(int, int)
// CHECK-NEXT:               IdExpr <9:12> add: int (int, int)
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           IntConstExpr <10:10> 0: int
// CHECK-NEXT:   ExternDecl <13:1>
// CHECK-NEXT:     FuncDecl <13:5> foo: int (int*, int (*)(int, int)) definition
// CHECK-NEXT:       Param <13:14> arr: int*
// CHECK-NEXT:       Param <13:25> func: int (*)(int, int)
// CHECK-NEXT:       CompoundStmt <13:42>
// CHECK-NEXT:         ReturnStmt <14:3>
// CHECK-NEXT:           FuncCallExpr <14:10> int
// CHECK-NEXT:             IdExpr <14:10> func: int (*)(int, int)
// CHECK-NEXT:             FuncCallExpr <14:15> int
// CHECK-NEXT:               IdExpr <14:15> func: int (*)(int, int)
// CHECK-NEXT:               FuncCallExpr <14:20> int
// CHECK-NEXT:                 IdExpr <14:20> func: int (*)(int, int)
// CHECK-NEXT:                 ArrSubExpr <14:25> int
// CHECK-NEXT:                   IdExpr <14:25> arr: int*
// CHECK-NEXT:                   IntConstExpr <14:29> 0: int
// CHECK-NEXT:                 ArrSubExpr <14:33> int
// CHECK-NEXT:                   IdExpr <14:33> arr: int*
// CHECK-NEXT:                   IntConstExpr <14:37> 1: int
// CHECK-NEXT:               ArrSubExpr <14:42> int
// CHECK-NEXT:                 IdExpr <14:42> arr: int*
// CHECK-NEXT:                 IntConstExpr <14:46> 2: int
// CHECK-NEXT:             ArrSubExpr <14:51> int
// CHECK-NEXT:               IdExpr <14:51> arr: int*
// CHECK-NEXT:               IntConstExpr <14:55> 3: int
// CHECK-EMPTY:
