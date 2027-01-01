int main() {
  // forward declaration
  union u;

  union shape {
    int square;
    int circle;
    int triangle;
  };

  union /* unnamed */ {
    int a;
    int b;
    int c;
    int d;
    int e;
  } u;

  // It's a legal case, but compilers like GCC may show warning of excessing elements.
  // The value of the members is 3.
  union shape s = {3, 4, 5};
  // Three members in circle variable share the same memory location, so every member is 1.
  union shape circle = {1};

  union shape a, *b, c[3];

  s.circle;

  union birth_place {
    int tw;
    int us;
  } yt = {1};

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           RecordDecl <3:9> union u
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           RecordDecl <5:9> union shape definition
// CHECK-NEXT:             FieldDecl <6:9> square: int
// CHECK-NEXT:             FieldDecl <7:9> circle: int
// CHECK-NEXT:             FieldDecl <8:9> triangle: int
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           RecordDecl <11:8> union (unnamed) definition
// CHECK-NEXT:             FieldDecl <12:9> a: int
// CHECK-NEXT:             FieldDecl <13:9> b: int
// CHECK-NEXT:             FieldDecl <14:9> c: int
// CHECK-NEXT:             FieldDecl <15:9> d: int
// CHECK-NEXT:             FieldDecl <16:9> e: int
// CHECK-NEXT:           VarDecl <17:5> u: union (unnamed)
// CHECK-NEXT:         DeclStmt <21:3>
// CHECK-NEXT:           VarDecl <21:15> s: union shape
// CHECK-NEXT:             InitListExpr <21:19> union shape
// CHECK-NEXT:               IntConstExpr <21:20> 3: int
// CHECK-NEXT:               IntConstExpr <21:23> 4: int
// CHECK-NEXT:               IntConstExpr <21:26> 5: int
// CHECK-NEXT:         DeclStmt <23:3>
// CHECK-NEXT:           VarDecl <23:15> circle: union shape
// CHECK-NEXT:             InitListExpr <23:24> union shape
// CHECK-NEXT:               IntConstExpr <23:25> 1: int
// CHECK-NEXT:         DeclStmt <25:3>
// CHECK-NEXT:           VarDecl <25:15> a: union shape
// CHECK-NEXT:           VarDecl <25:19> b: union shape*
// CHECK-NEXT:           VarDecl <25:22> c: union shape[3]
// CHECK-NEXT:         ExprStmt <27:3>
// CHECK-NEXT:           RecordMemExpr <27:3> .circle: int
// CHECK-NEXT:             IdExpr <27:3> s: union shape
// CHECK-NEXT:         DeclStmt <29:3>
// CHECK-NEXT:           RecordDecl <29:9> union birth_place definition
// CHECK-NEXT:             FieldDecl <30:9> tw: int
// CHECK-NEXT:             FieldDecl <31:9> us: int
// CHECK-NEXT:           VarDecl <32:5> yt: union birth_place
// CHECK-NEXT:             InitListExpr <32:10> union birth_place
// CHECK-NEXT:               IntConstExpr <32:11> 1: int
// CHECK-NEXT:         ReturnStmt <34:3>
// CHECK-NEXT:           IntConstExpr <34:10> 0: int
// CHECK-EMPTY:
