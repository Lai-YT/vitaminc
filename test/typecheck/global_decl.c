int a;
int b, c;
int arr[3] = {1, 2, 3};

struct Animal {
  int lion;
  int tiger;
};

int main() {
  b = c;
  arr[0] = 2;
  struct Animal cat = {1, 1};
  return b + arr[0] + cat.lion;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       VarDecl <1:5> a: int
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:       VarDecl <2:5> b: int
// CHECK-NEXT:       VarDecl <2:8> c: int
// CHECK-NEXT:   ExternDecl <3:1>
// CHECK-NEXT:     DeclStmt <3:1>
// CHECK-NEXT:       VarDecl <3:5> arr: int[3]
// CHECK-NEXT:         InitListExpr <3:14> int[3]
// CHECK-NEXT:           IntConstExpr <3:15> 1: int
// CHECK-NEXT:           IntConstExpr <3:18> 2: int
// CHECK-NEXT:           IntConstExpr <3:21> 3: int
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     DeclStmt <5:1>
// CHECK-NEXT:       RecordDecl <5:8> struct Animal definition
// CHECK-NEXT:         FieldDecl <6:7> lion: int
// CHECK-NEXT:         FieldDecl <7:7> tiger: int
// CHECK-NEXT:   ExternDecl <10:1>
// CHECK-NEXT:     FuncDecl <10:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <10:12>
// CHECK-NEXT:         ExprStmt <11:3>
// CHECK-NEXT:           SimpleAssignmentExpr <11:5> int
// CHECK-NEXT:             IdExpr <11:3> b: int
// CHECK-NEXT:             IdExpr <11:7> c: int
// CHECK-NEXT:         ExprStmt <12:3>
// CHECK-NEXT:           SimpleAssignmentExpr <12:10> int
// CHECK-NEXT:             ArrSubExpr <12:3> int
// CHECK-NEXT:               CastExpr <12:3> int*
// CHECK-NEXT:                 IdExpr <12:3> arr: int[3]
// CHECK-NEXT:               IntConstExpr <12:7> 0: int
// CHECK-NEXT:             IntConstExpr <12:12> 2: int
// CHECK-NEXT:         DeclStmt <13:3>
// CHECK-NEXT:           VarDecl <13:17> cat: struct Animal
// CHECK-NEXT:             InitListExpr <13:23> struct Animal
// CHECK-NEXT:               IntConstExpr <13:24> 1: int
// CHECK-NEXT:               IntConstExpr <13:27> 1: int
// CHECK-NEXT:         ReturnStmt <14:3>
// CHECK-NEXT:           BinaryExpr <14:21> int +
// CHECK-NEXT:             BinaryExpr <14:12> int +
// CHECK-NEXT:               IdExpr <14:10> b: int
// CHECK-NEXT:               ArrSubExpr <14:14> int
// CHECK-NEXT:                 CastExpr <14:14> int*
// CHECK-NEXT:                   IdExpr <14:14> arr: int[3]
// CHECK-NEXT:                 IntConstExpr <14:18> 0: int
// CHECK-NEXT:             RecordMemExpr <14:23> .lion: int
// CHECK-NEXT:               IdExpr <14:23> cat: struct Animal
// CHECK-EMPTY:
