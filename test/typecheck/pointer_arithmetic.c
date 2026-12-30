int main() {
  int arr[3] = {1, 2, 3};
  int* ptr = &arr[0];

  *(ptr + 2) = 4;
  *(++ptr) = 3;
  int a = *(ptr++);
  int b = *ptr;
  int c = *(ptr - 2);
  int d = &arr[2] - &arr[1];

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> arr: int[3]
// CHECK-NEXT:             InitListExpr <2:16> int[3]
// CHECK-NEXT:               IntConstExpr <2:17> 1: int
// CHECK-NEXT:               IntConstExpr <2:20> 2: int
// CHECK-NEXT:               IntConstExpr <2:23> 3: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:8> ptr: int*
// CHECK-NEXT:             UnaryExpr <3:14> int* &
// CHECK-NEXT:               ArrSubExpr <3:15> int
// CHECK-NEXT:                 CastExpr <3:15> int*
// CHECK-NEXT:                   IdExpr <3:15> arr: int[3]
// CHECK-NEXT:                 IntConstExpr <3:19> 0: int
// CHECK-NEXT:         ExprStmt <5:3>
// CHECK-NEXT:           SimpleAssignmentExpr <5:14> int
// CHECK-NEXT:             UnaryExpr <5:3> int *
// CHECK-NEXT:               BinaryExpr <5:9> int* +
// CHECK-NEXT:                 IdExpr <5:5> ptr: int*
// CHECK-NEXT:                 IntConstExpr <5:11> 2: int
// CHECK-NEXT:             IntConstExpr <5:16> 4: int
// CHECK-NEXT:         ExprStmt <6:3>
// CHECK-NEXT:           SimpleAssignmentExpr <6:12> int
// CHECK-NEXT:             UnaryExpr <6:3> int *
// CHECK-NEXT:               UnaryExpr <6:5> int* ++
// CHECK-NEXT:                 IdExpr <6:7> ptr: int*
// CHECK-NEXT:             IntConstExpr <6:14> 3: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> a: int
// CHECK-NEXT:             UnaryExpr <7:11> int *
// CHECK-NEXT:               PostfixArithExpr <7:13> int* ++
// CHECK-NEXT:                 IdExpr <7:13> ptr: int*
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> b: int
// CHECK-NEXT:             UnaryExpr <8:11> int *
// CHECK-NEXT:               IdExpr <8:12> ptr: int*
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:7> c: int
// CHECK-NEXT:             UnaryExpr <9:11> int *
// CHECK-NEXT:               BinaryExpr <9:17> int* -
// CHECK-NEXT:                 IdExpr <9:13> ptr: int*
// CHECK-NEXT:                 IntConstExpr <9:19> 2: int
// CHECK-NEXT:         DeclStmt <10:3>
// CHECK-NEXT:           VarDecl <10:7> d: int
// CHECK-NEXT:             BinaryExpr <10:19> int -
// CHECK-NEXT:               UnaryExpr <10:11> int* &
// CHECK-NEXT:                 ArrSubExpr <10:12> int
// CHECK-NEXT:                   CastExpr <10:12> int*
// CHECK-NEXT:                     IdExpr <10:12> arr: int[3]
// CHECK-NEXT:                   IntConstExpr <10:16> 2: int
// CHECK-NEXT:               UnaryExpr <10:21> int* &
// CHECK-NEXT:                 ArrSubExpr <10:22> int
// CHECK-NEXT:                   CastExpr <10:22> int*
// CHECK-NEXT:                     IdExpr <10:22> arr: int[3]
// CHECK-NEXT:                   IntConstExpr <10:26> 1: int
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           IntConstExpr <12:10> 0: int
// CHECK-EMPTY:
