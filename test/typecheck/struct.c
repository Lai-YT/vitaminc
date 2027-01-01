int main() {
  // forward declaration
  struct ss;

  struct birth {
    int date;
    int month;
    int year;
  };

  struct /* unnamed */ {
    int quarter;
    int dime;
    int penny;
  } s;

  struct birth bd = {1, 1, 1995};

  struct birth a, *b, c[3];

  bd.date;

  struct animal {
    int lion;
    int tiger;
    int giraffe;
  } zoo;

  struct book {
    int fiction;
    int sci_fi;
    int history;
  } library = {100, 50, 500};

  struct {
    int x;
    int y;
  } p1;
  p1.x = 1;
  p1.y = 1;

  struct {
    int x, y;
  } p2 = {2, 2};

  struct Node {
    int v;
    struct Node* next;
  };

  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           RecordDecl <3:10> struct ss
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           RecordDecl <5:10> struct birth definition
// CHECK-NEXT:             FieldDecl <6:9> date: int
// CHECK-NEXT:             FieldDecl <7:9> month: int
// CHECK-NEXT:             FieldDecl <8:9> year: int
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           RecordDecl <11:9> struct (unnamed) definition
// CHECK-NEXT:             FieldDecl <12:9> quarter: int
// CHECK-NEXT:             FieldDecl <13:9> dime: int
// CHECK-NEXT:             FieldDecl <14:9> penny: int
// CHECK-NEXT:           VarDecl <15:5> s: struct (unnamed)
// CHECK-NEXT:         DeclStmt <17:3>
// CHECK-NEXT:           VarDecl <17:16> bd: struct birth
// CHECK-NEXT:             InitListExpr <17:21> struct birth
// CHECK-NEXT:               IntConstExpr <17:22> 1: int
// CHECK-NEXT:               IntConstExpr <17:25> 1: int
// CHECK-NEXT:               IntConstExpr <17:28> 1995: int
// CHECK-NEXT:         DeclStmt <19:3>
// CHECK-NEXT:           VarDecl <19:16> a: struct birth
// CHECK-NEXT:           VarDecl <19:20> b: struct birth*
// CHECK-NEXT:           VarDecl <19:23> c: struct birth[3]
// CHECK-NEXT:         ExprStmt <21:3>
// CHECK-NEXT:           RecordMemExpr <21:3> .date: int
// CHECK-NEXT:             IdExpr <21:3> bd: struct birth
// CHECK-NEXT:         DeclStmt <23:3>
// CHECK-NEXT:           RecordDecl <23:10> struct animal definition
// CHECK-NEXT:             FieldDecl <24:9> lion: int
// CHECK-NEXT:             FieldDecl <25:9> tiger: int
// CHECK-NEXT:             FieldDecl <26:9> giraffe: int
// CHECK-NEXT:           VarDecl <27:5> zoo: struct animal
// CHECK-NEXT:         DeclStmt <29:3>
// CHECK-NEXT:           RecordDecl <29:10> struct book definition
// CHECK-NEXT:             FieldDecl <30:9> fiction: int
// CHECK-NEXT:             FieldDecl <31:9> sci_fi: int
// CHECK-NEXT:             FieldDecl <32:9> history: int
// CHECK-NEXT:           VarDecl <33:5> library: struct book
// CHECK-NEXT:             InitListExpr <33:15> struct book
// CHECK-NEXT:               IntConstExpr <33:16> 100: int
// CHECK-NEXT:               IntConstExpr <33:21> 50: int
// CHECK-NEXT:               IntConstExpr <33:25> 500: int
// CHECK-NEXT:         DeclStmt <35:3>
// CHECK-NEXT:           RecordDecl <35:9> struct (unnamed) definition
// CHECK-NEXT:             FieldDecl <36:9> x: int
// CHECK-NEXT:             FieldDecl <37:9> y: int
// CHECK-NEXT:           VarDecl <38:5> p1: struct (unnamed)
// CHECK-NEXT:         ExprStmt <39:3>
// CHECK-NEXT:           SimpleAssignmentExpr <39:8> int
// CHECK-NEXT:             RecordMemExpr <39:3> .x: int
// CHECK-NEXT:               IdExpr <39:3> p1: struct (unnamed)
// CHECK-NEXT:             IntConstExpr <39:10> 1: int
// CHECK-NEXT:         ExprStmt <40:3>
// CHECK-NEXT:           SimpleAssignmentExpr <40:8> int
// CHECK-NEXT:             RecordMemExpr <40:3> .y: int
// CHECK-NEXT:               IdExpr <40:3> p1: struct (unnamed)
// CHECK-NEXT:             IntConstExpr <40:10> 1: int
// CHECK-NEXT:         DeclStmt <42:3>
// CHECK-NEXT:           RecordDecl <42:9> struct (unnamed) definition
// CHECK-NEXT:             FieldDecl <43:9> x: int
// CHECK-NEXT:             FieldDecl <43:12> y: int
// CHECK-NEXT:           VarDecl <44:5> p2: struct (unnamed)
// CHECK-NEXT:             InitListExpr <44:10> struct (unnamed)
// CHECK-NEXT:               IntConstExpr <44:11> 2: int
// CHECK-NEXT:               IntConstExpr <44:14> 2: int
// CHECK-NEXT:         DeclStmt <46:3>
// CHECK-NEXT:           RecordDecl <46:10> struct Node definition
// CHECK-NEXT:             FieldDecl <47:9> v: int
// CHECK-NEXT:             FieldDecl <48:18> next: struct Node*
// CHECK-NEXT:         ReturnStmt <51:3>
// CHECK-NEXT:           IntConstExpr <51:10> 0: int
// CHECK-EMPTY:
