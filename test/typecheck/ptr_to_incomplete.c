struct S;
struct S* get_s(void);

struct S {
  int x;
};

struct Implicit* imp;
struct Implicit {
  int y;
};

union U;
union U* up;
union U {
  int a;
  char b;
};

struct Outer {
  int outer_val;
};

int main(void) {
  int v1 = get_s()->x;

  struct Node;
  struct Node* early;
  struct List {
    struct Node* head;
  };
  struct Node {
    int v;
    struct Node* next;
  };
  struct Node one = {1};
  early = &one;
  struct List l = {&one};
  early->v = 3;
  l.head->v = 2;

  struct Implicit i = {20};
  imp = &i;
  int v2 = imp->y;

  union U u = {30};
  up = &u;
  int v3 = up->a;

  struct Outer o = {40};
  struct Outer* op = &o;
  {
    struct Outer {
      int inner_val;
    };
    int v4 = op->outer_val;
  }

  return v1 + v2 + v3;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct S
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:       FuncDecl <2:11> get_s: struct S* ()
// CHECK-NEXT:   ExternDecl <4:1>
// CHECK-NEXT:     DeclStmt <4:1>
// CHECK-NEXT:       RecordDecl <4:8> struct S definition
// CHECK-NEXT:         FieldDecl <5:7> x: int
// CHECK-NEXT:   ExternDecl <8:1>
// CHECK-NEXT:     DeclStmt <8:1>
// CHECK-NEXT:       VarDecl <8:18> imp: struct Implicit*
// CHECK-NEXT:   ExternDecl <9:1>
// CHECK-NEXT:     DeclStmt <9:1>
// CHECK-NEXT:       RecordDecl <9:8> struct Implicit definition
// CHECK-NEXT:         FieldDecl <10:7> y: int
// CHECK-NEXT:   ExternDecl <13:1>
// CHECK-NEXT:     DeclStmt <13:1>
// CHECK-NEXT:       RecordDecl <13:7> union U
// CHECK-NEXT:   ExternDecl <14:1>
// CHECK-NEXT:     DeclStmt <14:1>
// CHECK-NEXT:       VarDecl <14:10> up: union U*
// CHECK-NEXT:   ExternDecl <15:1>
// CHECK-NEXT:     DeclStmt <15:1>
// CHECK-NEXT:       RecordDecl <15:7> union U definition
// CHECK-NEXT:         FieldDecl <16:7> a: int
// CHECK-NEXT:         FieldDecl <17:8> b: char
// CHECK-NEXT:   ExternDecl <20:1>
// CHECK-NEXT:     DeclStmt <20:1>
// CHECK-NEXT:       RecordDecl <20:8> struct Outer definition
// CHECK-NEXT:         FieldDecl <21:7> outer_val: int
// CHECK-NEXT:   ExternDecl <24:1>
// CHECK-NEXT:     FuncDecl <24:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <24:16>
// CHECK-NEXT:         DeclStmt <25:3>
// CHECK-NEXT:           VarDecl <25:7> v1: int
// CHECK-NEXT:             RecordMemExpr <25:12> ->x: int
// CHECK-NEXT:               FuncCallExpr <25:12> struct S*
// CHECK-NEXT:                 CastExpr <25:12> struct S* (*)()
// CHECK-NEXT:                   IdExpr <25:12> get_s: struct S* ()
// CHECK-NEXT:         DeclStmt <27:3>
// CHECK-NEXT:           RecordDecl <27:10> struct Node
// CHECK-NEXT:         DeclStmt <28:3>
// CHECK-NEXT:           VarDecl <28:16> early: struct Node*
// CHECK-NEXT:         DeclStmt <29:3>
// CHECK-NEXT:           RecordDecl <29:10> struct List definition
// CHECK-NEXT:             FieldDecl <30:18> head: struct Node*
// CHECK-NEXT:         DeclStmt <32:3>
// CHECK-NEXT:           RecordDecl <32:10> struct Node definition
// CHECK-NEXT:             FieldDecl <33:9> v: int
// CHECK-NEXT:             FieldDecl <34:18> next: struct Node*
// CHECK-NEXT:         DeclStmt <36:3>
// CHECK-NEXT:           VarDecl <36:15> one: struct Node
// CHECK-NEXT:             InitListExpr <36:21> struct Node
// CHECK-NEXT:               IntConstExpr <36:22> 1: int
// CHECK-NEXT:         ExprStmt <37:3>
// CHECK-NEXT:           SimpleAssignmentExpr <37:9> struct Node*
// CHECK-NEXT:             IdExpr <37:3> early: struct Node*
// CHECK-NEXT:             UnaryExpr <37:11> struct Node* &
// CHECK-NEXT:               IdExpr <37:12> one: struct Node
// CHECK-NEXT:         DeclStmt <38:3>
// CHECK-NEXT:           VarDecl <38:15> l: struct List
// CHECK-NEXT:             InitListExpr <38:19> struct List
// CHECK-NEXT:               UnaryExpr <38:20> struct Node* &
// CHECK-NEXT:                 IdExpr <38:21> one: struct Node
// CHECK-NEXT:         ExprStmt <39:3>
// CHECK-NEXT:           SimpleAssignmentExpr <39:12> int
// CHECK-NEXT:             RecordMemExpr <39:3> ->v: int
// CHECK-NEXT:               IdExpr <39:3> early: struct Node*
// CHECK-NEXT:             IntConstExpr <39:14> 3: int
// CHECK-NEXT:         ExprStmt <40:3>
// CHECK-NEXT:           SimpleAssignmentExpr <40:13> int
// CHECK-NEXT:             RecordMemExpr <40:3> ->v: int
// CHECK-NEXT:               RecordMemExpr <40:3> .head: struct Node*
// CHECK-NEXT:                 IdExpr <40:3> l: struct List
// CHECK-NEXT:             IntConstExpr <40:15> 2: int
// CHECK-NEXT:         DeclStmt <42:3>
// CHECK-NEXT:           VarDecl <42:19> i: struct Implicit
// CHECK-NEXT:             InitListExpr <42:23> struct Implicit
// CHECK-NEXT:               IntConstExpr <42:24> 20: int
// CHECK-NEXT:         ExprStmt <43:3>
// CHECK-NEXT:           SimpleAssignmentExpr <43:7> struct Implicit*
// CHECK-NEXT:             IdExpr <43:3> imp: struct Implicit*
// CHECK-NEXT:             UnaryExpr <43:9> struct Implicit* &
// CHECK-NEXT:               IdExpr <43:10> i: struct Implicit
// CHECK-NEXT:         DeclStmt <44:3>
// CHECK-NEXT:           VarDecl <44:7> v2: int
// CHECK-NEXT:             RecordMemExpr <44:12> ->y: int
// CHECK-NEXT:               IdExpr <44:12> imp: struct Implicit*
// CHECK-NEXT:         DeclStmt <46:3>
// CHECK-NEXT:           VarDecl <46:11> u: union U
// CHECK-NEXT:             InitListExpr <46:15> union U
// CHECK-NEXT:               IntConstExpr <46:16> 30: int
// CHECK-NEXT:         ExprStmt <47:3>
// CHECK-NEXT:           SimpleAssignmentExpr <47:6> union U*
// CHECK-NEXT:             IdExpr <47:3> up: union U*
// CHECK-NEXT:             UnaryExpr <47:8> union U* &
// CHECK-NEXT:               IdExpr <47:9> u: union U
// CHECK-NEXT:         DeclStmt <48:3>
// CHECK-NEXT:           VarDecl <48:7> v3: int
// CHECK-NEXT:             RecordMemExpr <48:12> ->a: int
// CHECK-NEXT:               IdExpr <48:12> up: union U*
// CHECK-NEXT:         DeclStmt <50:3>
// CHECK-NEXT:           VarDecl <50:16> o: struct Outer
// CHECK-NEXT:             InitListExpr <50:20> struct Outer
// CHECK-NEXT:               IntConstExpr <50:21> 40: int
// CHECK-NEXT:         DeclStmt <51:3>
// CHECK-NEXT:           VarDecl <51:17> op: struct Outer*
// CHECK-NEXT:             UnaryExpr <51:22> struct Outer* &
// CHECK-NEXT:               IdExpr <51:23> o: struct Outer
// CHECK-NEXT:         CompoundStmt <52:3>
// CHECK-NEXT:           DeclStmt <53:5>
// CHECK-NEXT:             RecordDecl <53:12> struct Outer definition
// CHECK-NEXT:               FieldDecl <54:11> inner_val: int
// CHECK-NEXT:           DeclStmt <56:5>
// CHECK-NEXT:             VarDecl <56:9> v4: int
// CHECK-NEXT:               RecordMemExpr <56:14> ->outer_val: int
// CHECK-NEXT:                 IdExpr <56:14> op: struct Outer*
// CHECK-NEXT:         ReturnStmt <59:3>
// CHECK-NEXT:           BinaryExpr <59:18> int +
// CHECK-NEXT:             BinaryExpr <59:13> int +
// CHECK-NEXT:               IdExpr <59:10> v1: int
// CHECK-NEXT:               IdExpr <59:15> v2: int
// CHECK-NEXT:             IdExpr <59:20> v3: int
// CHECK-EMPTY:
