int main() {
  int x = 25;
  int category = 0;

  if (x < 10) {
    if (x < 5) {
      category = 1;
    } else {
      category = 2;
    }
  } else {
    if (x > 20) {
      category = 4;
    } else {
      category = 3;
    }
  }

  if (x < 10)
    if (x < 5)
      category = 1;
    else
      category = 2;
  else
    category = 3;

  return category;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:7> x: int
// CHECK-NEXT:             IntConstExpr <2:11> 25: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> category: int
// CHECK-NEXT:             IntConstExpr <3:18> 0: int
// CHECK-NEXT:         IfStmt <5:3>
// CHECK-NEXT:           BinaryExpr <5:9> int <
// CHECK-NEXT:             IdExpr <5:7> x: int
// CHECK-NEXT:             IntConstExpr <5:11> 10: int
// CHECK-NEXT:           // Then
// CHECK-NEXT:           CompoundStmt <5:15>
// CHECK-NEXT:             IfStmt <6:5>
// CHECK-NEXT:               BinaryExpr <6:11> int <
// CHECK-NEXT:                 IdExpr <6:9> x: int
// CHECK-NEXT:                 IntConstExpr <6:13> 5: int
// CHECK-NEXT:               // Then
// CHECK-NEXT:               CompoundStmt <6:16>
// CHECK-NEXT:                 ExprStmt <7:7>
// CHECK-NEXT:                   SimpleAssignmentExpr <7:16> int
// CHECK-NEXT:                     IdExpr <7:7> category: int
// CHECK-NEXT:                     IntConstExpr <7:18> 1: int
// CHECK-NEXT:               // Else
// CHECK-NEXT:               CompoundStmt <8:12>
// CHECK-NEXT:                 ExprStmt <9:7>
// CHECK-NEXT:                   SimpleAssignmentExpr <9:16> int
// CHECK-NEXT:                     IdExpr <9:7> category: int
// CHECK-NEXT:                     IntConstExpr <9:18> 2: int
// CHECK-NEXT:           // Else
// CHECK-NEXT:           CompoundStmt <11:10>
// CHECK-NEXT:             IfStmt <12:5>
// CHECK-NEXT:               BinaryExpr <12:11> int >
// CHECK-NEXT:                 IdExpr <12:9> x: int
// CHECK-NEXT:                 IntConstExpr <12:13> 20: int
// CHECK-NEXT:               // Then
// CHECK-NEXT:               CompoundStmt <12:17>
// CHECK-NEXT:                 ExprStmt <13:7>
// CHECK-NEXT:                   SimpleAssignmentExpr <13:16> int
// CHECK-NEXT:                     IdExpr <13:7> category: int
// CHECK-NEXT:                     IntConstExpr <13:18> 4: int
// CHECK-NEXT:               // Else
// CHECK-NEXT:               CompoundStmt <14:12>
// CHECK-NEXT:                 ExprStmt <15:7>
// CHECK-NEXT:                   SimpleAssignmentExpr <15:16> int
// CHECK-NEXT:                     IdExpr <15:7> category: int
// CHECK-NEXT:                     IntConstExpr <15:18> 3: int
// CHECK-NEXT:         IfStmt <19:3>
// CHECK-NEXT:           BinaryExpr <19:9> int <
// CHECK-NEXT:             IdExpr <19:7> x: int
// CHECK-NEXT:             IntConstExpr <19:11> 10: int
// CHECK-NEXT:           // Then
// CHECK-NEXT:           IfStmt <20:5>
// CHECK-NEXT:             BinaryExpr <20:11> int <
// CHECK-NEXT:               IdExpr <20:9> x: int
// CHECK-NEXT:               IntConstExpr <20:13> 5: int
// CHECK-NEXT:             // Then
// CHECK-NEXT:             ExprStmt <21:7>
// CHECK-NEXT:               SimpleAssignmentExpr <21:16> int
// CHECK-NEXT:                 IdExpr <21:7> category: int
// CHECK-NEXT:                 IntConstExpr <21:18> 1: int
// CHECK-NEXT:             // Else
// CHECK-NEXT:             ExprStmt <23:7>
// CHECK-NEXT:               SimpleAssignmentExpr <23:16> int
// CHECK-NEXT:                 IdExpr <23:7> category: int
// CHECK-NEXT:                 IntConstExpr <23:18> 2: int
// CHECK-NEXT:           // Else
// CHECK-NEXT:           ExprStmt <25:5>
// CHECK-NEXT:             SimpleAssignmentExpr <25:14> int
// CHECK-NEXT:               IdExpr <25:5> category: int
// CHECK-NEXT:               IntConstExpr <25:16> 3: int
// CHECK-NEXT:         ReturnStmt <27:3>
// CHECK-NEXT:           IdExpr <27:10> category: int
// CHECK-EMPTY:
