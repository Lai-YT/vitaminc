int main() {
  int i;
  int* p;
  // The operands of the comma operator can have any type.
  return (p = &i, i = 0, 3);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> i: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:8> p: int*
// CHECK-NEXT:         ReturnStmt <5:3>
// CHECK-NEXT:           BinaryExpr <5:24> int ,
// CHECK-NEXT:             BinaryExpr <5:17> int ,
// CHECK-NEXT:               SimpleAssignmentExpr <5:13> int*
// CHECK-NEXT:                 IdExpr <5:11> p: int*
// CHECK-NEXT:                 UnaryExpr <5:15> int* &
// CHECK-NEXT:                   IdExpr <5:16> i: int
// CHECK-NEXT:               SimpleAssignmentExpr <5:21> int
// CHECK-NEXT:                 IdExpr <5:19> i: int
// CHECK-NEXT:                 IntConstExpr <5:23> 0: int
// CHECK-NEXT:             IntConstExpr <5:26> 3: int
// CHECK-EMPTY:
