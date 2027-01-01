struct List {
  struct Node {
    int value;
    struct Node* next;
  } *head, *tail;

  enum Kind { kFirst, kLast } kind;

  union Payload {
    int integer;
    char character;
  } payload;
};

struct Node n;

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct List definition
// CHECK-NEXT:         RecordDecl <2:10> struct Node definition
// CHECK-NEXT:           FieldDecl <3:9> value: int
// CHECK-NEXT:           FieldDecl <4:18> next: struct Node*
// CHECK-NEXT:         FieldDecl <5:6> head: struct Node*
// CHECK-NEXT:         FieldDecl <5:13> tail: struct Node*
// CHECK-NEXT:         EnumDecl <7:8> enum Kind
// CHECK-NEXT:           EnumConstDecl <7:15> kFirst: int
// CHECK-NEXT:           EnumConstDecl <7:23> kLast: int
// CHECK-NEXT:         FieldDecl <7:31> kind: enum Kind
// CHECK-NEXT:         RecordDecl <9:9> union Payload definition
// CHECK-NEXT:           FieldDecl <10:9> integer: int
// CHECK-NEXT:           FieldDecl <11:10> character: char
// CHECK-NEXT:         FieldDecl <12:5> payload: union Payload
// CHECK-NEXT:   ExternDecl <15:1>
// CHECK-NEXT:     DeclStmt <15:1>
// CHECK-NEXT:       VarDecl <15:13> n: struct Node
// CHECK-EMPTY:
