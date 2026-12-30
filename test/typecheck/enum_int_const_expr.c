enum E {
  BASE = 3,
  NEXT = BASE + 2,
  AFTER,
  TWICE = NEXT << 1,
  CHOICE = 1 ? TWICE : 0,
};

int main() {
  switch (NEXT) {
    case BASE + 2:
      return AFTER;
  }
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       EnumDecl <1:6> enum E
// CHECK-NEXT:         EnumConstDecl <2:3> BASE: int
// CHECK-NEXT:           IntConstExpr <2:10> 3: int
// CHECK-NEXT:         EnumConstDecl <3:3> NEXT: int
// CHECK-NEXT:           BinaryExpr <3:15> int +
// CHECK-NEXT:             IdExpr <3:10> BASE: int
// CHECK-NEXT:               IntConstExpr <3:10> 3: int
// CHECK-NEXT:             IntConstExpr <3:17> 2: int
// CHECK-NEXT:         EnumConstDecl <4:3> AFTER: int
// CHECK-NEXT:         EnumConstDecl <5:3> TWICE: int
// CHECK-NEXT:           BinaryExpr <5:16> int <<
// CHECK-NEXT:             IdExpr <5:11> NEXT: int
// CHECK-NEXT:               IntConstExpr <5:11> 5: int
// CHECK-NEXT:             IntConstExpr <5:19> 1: int
// CHECK-NEXT:         EnumConstDecl <6:3> CHOICE: int
// CHECK-NEXT:           CondExpr <6:14> int
// CHECK-NEXT:             IntConstExpr <6:12> 1: int
// CHECK-NEXT:             IdExpr <6:16> TWICE: int
// CHECK-NEXT:               IntConstExpr <6:16> 10: int
// CHECK-NEXT:             IntConstExpr <6:24> 0: int
// CHECK-NEXT:   ExternDecl <9:1>
// CHECK-NEXT:     FuncDecl <9:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <9:12>
// CHECK-NEXT:         SwitchStmt <10:3>
// CHECK-NEXT:           IdExpr <10:11> NEXT: int
// CHECK-NEXT:             IntConstExpr <10:11> 5: int
// CHECK-NEXT:           CompoundStmt <10:17>
// CHECK-NEXT:             CaseStmt <11:5>
// CHECK-NEXT:               BinaryExpr <11:15> int +
// CHECK-NEXT:                 IdExpr <11:10> BASE: int
// CHECK-NEXT:                   IntConstExpr <11:10> 3: int
// CHECK-NEXT:                 IntConstExpr <11:17> 2: int
// CHECK-NEXT:               ReturnStmt <12:7>
// CHECK-NEXT:                 IdExpr <12:14> AFTER: int
// CHECK-NEXT:                   IntConstExpr <12:14> 6: int
// CHECK-NEXT:         ReturnStmt <14:3>
// CHECK-NEXT:           IntConstExpr <14:10> 0: int
// CHECK-EMPTY:
