struct Pair {
  int x;
  int y;
};

int main() {
  int a;
  int b;
  int c = (a = b = 3 + 2) + 1;
  struct Pair p1 = {1, 2};
  struct Pair p2;
  p2 = p1;
  return a + b + c + p2.x;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct Pair definition
// CHECK-NEXT:         FieldDecl <2:7> x: int
// CHECK-NEXT:         FieldDecl <3:7> y: int
// CHECK-NEXT:   ExternDecl <6:1>
// CHECK-NEXT:     FuncDecl <6:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <6:12>
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> a: int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> b: int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:7> c: int
// CHECK-NEXT:             BinaryExpr <9:27> int +
// CHECK-NEXT:               SimpleAssignmentExpr <9:14> int
// CHECK-NEXT:                 IdExpr <9:12> a: int
// CHECK-NEXT:                 SimpleAssignmentExpr <9:18> int
// CHECK-NEXT:                   IdExpr <9:16> b: int
// CHECK-NEXT:                   BinaryExpr <9:22> int +
// CHECK-NEXT:                     IntConstExpr <9:20> 3: int
// CHECK-NEXT:                     IntConstExpr <9:24> 2: int
// CHECK-NEXT:               IntConstExpr <9:29> 1: int
// CHECK-NEXT:         DeclStmt <10:3>
// CHECK-NEXT:           VarDecl <10:15> p1: struct Pair
// CHECK-NEXT:             InitListExpr <10:20> struct Pair
// CHECK-NEXT:               IntConstExpr <10:21> 1: int
// CHECK-NEXT:               IntConstExpr <10:24> 2: int
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           VarDecl <11:15> p2: struct Pair
// CHECK-NEXT:         ExprStmt <12:3>
// CHECK-NEXT:           SimpleAssignmentExpr <12:6> struct Pair
// CHECK-NEXT:             IdExpr <12:3> p2: struct Pair
// CHECK-NEXT:             IdExpr <12:8> p1: struct Pair
// CHECK-NEXT:         ReturnStmt <13:3>
// CHECK-NEXT:           BinaryExpr <13:20> int +
// CHECK-NEXT:             BinaryExpr <13:16> int +
// CHECK-NEXT:               BinaryExpr <13:12> int +
// CHECK-NEXT:                 IdExpr <13:10> a: int
// CHECK-NEXT:                 IdExpr <13:14> b: int
// CHECK-NEXT:               IdExpr <13:18> c: int
// CHECK-NEXT:             RecordMemExpr <13:22> .x: int
// CHECK-NEXT:               IdExpr <13:22> p2: struct Pair
// CHECK-EMPTY:
