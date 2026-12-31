enum {
  FALSE,
  TRUE,
};

int main() {
  int f = TRUE;

  enum Color {
    RED,  // 0
    GREEN = 2,
    BLUE,
  };

  // Convertible to int.
  int r = RED;
  enum Color b = GREEN;
  int c = b;

  // Enum constants are visible in the scope even if it's declared with a
  // variable.
  enum {
    MONDAY = 1,
    TUESDAY,
    WEDNESDAY = TUESDAY + 1,
    THURSDAY,
    FRIDAY = 5,
    SATURDAY,
    SUNDAY,
  } w = MONDAY;
  int t = TUESDAY;

  enum E { E = sizeof(enum E*) };

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       EnumDecl <1:5> enum (unnamed)
// CHECK-NEXT:         EnumConstDecl <2:3> FALSE: int
// CHECK-NEXT:         EnumConstDecl <3:3> TRUE: int
// CHECK-NEXT:   ExternDecl <6:1>
// CHECK-NEXT:     FuncDecl <6:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <6:12>
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:7> f: int
// CHECK-NEXT:             IdExpr <7:11> TRUE: int
// CHECK-NEXT:               IntConstExpr <7:11> 1: int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           EnumDecl <9:8> enum Color
// CHECK-NEXT:             EnumConstDecl <10:5> RED: int
// CHECK-NEXT:             EnumConstDecl <11:5> GREEN: int
// CHECK-NEXT:               IntConstExpr <11:13> 2: int
// CHECK-NEXT:             EnumConstDecl <12:5> BLUE: int
// CHECK-NEXT:         DeclStmt <16:3>
// CHECK-NEXT:           VarDecl <16:7> r: int
// CHECK-NEXT:             IdExpr <16:11> RED: int
// CHECK-NEXT:               IntConstExpr <16:11> 0: int
// CHECK-NEXT:         DeclStmt <17:3>
// CHECK-NEXT:           VarDecl <17:14> b: enum Color
// CHECK-NEXT:             IdExpr <17:18> GREEN: int
// CHECK-NEXT:               IntConstExpr <17:18> 2: int
// CHECK-NEXT:         DeclStmt <18:3>
// CHECK-NEXT:           VarDecl <18:7> c: int
// CHECK-NEXT:             IdExpr <18:11> b: enum Color
// CHECK-NEXT:         DeclStmt <22:3>
// CHECK-NEXT:           EnumDecl <22:7> enum (unnamed)
// CHECK-NEXT:             EnumConstDecl <23:5> MONDAY: int
// CHECK-NEXT:               IntConstExpr <23:14> 1: int
// CHECK-NEXT:             EnumConstDecl <24:5> TUESDAY: int
// CHECK-NEXT:             EnumConstDecl <25:5> WEDNESDAY: int
// CHECK-NEXT:               BinaryExpr <25:25> int +
// CHECK-NEXT:                 IdExpr <25:17> TUESDAY: int
// CHECK-NEXT:                   IntConstExpr <25:17> 2: int
// CHECK-NEXT:                 IntConstExpr <25:27> 1: int
// CHECK-NEXT:             EnumConstDecl <26:5> THURSDAY: int
// CHECK-NEXT:             EnumConstDecl <27:5> FRIDAY: int
// CHECK-NEXT:               IntConstExpr <27:14> 5: int
// CHECK-NEXT:             EnumConstDecl <28:5> SATURDAY: int
// CHECK-NEXT:             EnumConstDecl <29:5> SUNDAY: int
// CHECK-NEXT:           VarDecl <30:5> w: enum (unnamed)
// CHECK-NEXT:             IdExpr <30:9> MONDAY: int
// CHECK-NEXT:               IntConstExpr <30:9> 1: int
// CHECK-NEXT:         DeclStmt <31:3>
// CHECK-NEXT:           VarDecl <31:7> t: int
// CHECK-NEXT:             IdExpr <31:11> TUESDAY: int
// CHECK-NEXT:               IntConstExpr <31:11> 2: int
// CHECK-NEXT:         DeclStmt <33:3>
// CHECK-NEXT:           EnumDecl <33:8> enum E
// CHECK-NEXT:             EnumConstDecl <33:12> E: int
// CHECK-NEXT:               UnaryExpr <33:16> unsigned int sizeof
// CHECK-NEXT:                 enum E*
// CHECK-NEXT:         ReturnStmt <35:3>
// CHECK-NEXT:           IntConstExpr <35:10> 0: int
// CHECK-EMPTY:
