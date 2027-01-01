struct Header {
  int tag;
  int len;
};

struct Derived {
  int tag;
  int len;
  char payload[4];
};

void helper(void) {}

int main() {
  unsigned int u = 20;
  char ec = (char)300;
  unsigned int eu = (unsigned int)-1;
  int ei = (int)u;
  char ep = (char)(int)&ec;

  struct Derived d;
  d.tag = 7;
  d.len = 12;
  struct Header* h = (struct Header*)&d;

  char arr[4] = "abc";
  void* vp_arr = (void*)arr;
  void* vp_fn = (void*)helper;
  void* vp_null = (void*)0;

  return ei + (int)ec + (int)eu + ep + h->tag + (vp_arr != vp_fn) + (vp_null == (void*)0);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       RecordDecl <1:8> struct Header definition
// CHECK-NEXT:         FieldDecl <2:7> tag: int
// CHECK-NEXT:         FieldDecl <3:7> len: int
// CHECK-NEXT:   ExternDecl <6:1>
// CHECK-NEXT:     DeclStmt <6:1>
// CHECK-NEXT:       RecordDecl <6:8> struct Derived definition
// CHECK-NEXT:         FieldDecl <7:7> tag: int
// CHECK-NEXT:         FieldDecl <8:7> len: int
// CHECK-NEXT:         FieldDecl <9:8> payload: char[4]
// CHECK-NEXT:   ExternDecl <12:1>
// CHECK-NEXT:     FuncDecl <12:6> helper: void () definition
// CHECK-NEXT:       CompoundStmt <12:19>
// CHECK-NEXT:   ExternDecl <14:1>
// CHECK-NEXT:     FuncDecl <14:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <14:12>
// CHECK-NEXT:         DeclStmt <15:3>
// CHECK-NEXT:           VarDecl <15:16> u: unsigned int
// CHECK-NEXT:             CastExpr <15:20> unsigned int
// CHECK-NEXT:               IntConstExpr <15:20> 20: int
// CHECK-NEXT:         DeclStmt <16:3>
// CHECK-NEXT:           VarDecl <16:8> ec: char
// CHECK-NEXT:             CastExpr <16:13> char
// CHECK-NEXT:               IntConstExpr <16:19> 300: int
// CHECK-NEXT:         DeclStmt <17:3>
// CHECK-NEXT:           VarDecl <17:16> eu: unsigned int
// CHECK-NEXT:             CastExpr <17:21> unsigned int
// CHECK-NEXT:               UnaryExpr <17:35> int -
// CHECK-NEXT:                 IntConstExpr <17:36> 1: int
// CHECK-NEXT:         DeclStmt <18:3>
// CHECK-NEXT:           VarDecl <18:7> ei: int
// CHECK-NEXT:             CastExpr <18:12> int
// CHECK-NEXT:               IdExpr <18:17> u: unsigned int
// CHECK-NEXT:         DeclStmt <19:3>
// CHECK-NEXT:           VarDecl <19:8> ep: char
// CHECK-NEXT:             CastExpr <19:13> char
// CHECK-NEXT:               CastExpr <19:19> int
// CHECK-NEXT:                 UnaryExpr <19:24> char* &
// CHECK-NEXT:                   IdExpr <19:25> ec: char
// CHECK-NEXT:         DeclStmt <21:3>
// CHECK-NEXT:           VarDecl <21:18> d: struct Derived
// CHECK-NEXT:         ExprStmt <22:3>
// CHECK-NEXT:           SimpleAssignmentExpr <22:9> int
// CHECK-NEXT:             RecordMemExpr <22:3> .tag: int
// CHECK-NEXT:               IdExpr <22:3> d: struct Derived
// CHECK-NEXT:             IntConstExpr <22:11> 7: int
// CHECK-NEXT:         ExprStmt <23:3>
// CHECK-NEXT:           SimpleAssignmentExpr <23:9> int
// CHECK-NEXT:             RecordMemExpr <23:3> .len: int
// CHECK-NEXT:               IdExpr <23:3> d: struct Derived
// CHECK-NEXT:             IntConstExpr <23:11> 12: int
// CHECK-NEXT:         DeclStmt <24:3>
// CHECK-NEXT:           VarDecl <24:18> h: struct Header*
// CHECK-NEXT:             CastExpr <24:22> struct Header*
// CHECK-NEXT:               UnaryExpr <24:38> struct Derived* &
// CHECK-NEXT:                 IdExpr <24:39> d: struct Derived
// CHECK-NEXT:         DeclStmt <26:3>
// CHECK-NEXT:           VarDecl <26:8> arr: char[4]
// CHECK-NEXT:             StrLiteralExpr <26:17> "abc": char[4]
// CHECK-NEXT:         DeclStmt <27:3>
// CHECK-NEXT:           VarDecl <27:9> vp_arr: void*
// CHECK-NEXT:             CastExpr <27:18> void*
// CHECK-NEXT:               CastExpr <27:25> char*
// CHECK-NEXT:                 IdExpr <27:25> arr: char[4]
// CHECK-NEXT:         DeclStmt <28:3>
// CHECK-NEXT:           VarDecl <28:9> vp_fn: void*
// CHECK-NEXT:             CastExpr <28:17> void*
// CHECK-NEXT:               CastExpr <28:24> void (*)()
// CHECK-NEXT:                 IdExpr <28:24> helper: void ()
// CHECK-NEXT:         DeclStmt <29:3>
// CHECK-NEXT:           VarDecl <29:9> vp_null: void*
// CHECK-NEXT:             CastExpr <29:19> void*
// CHECK-NEXT:               IntConstExpr <29:26> 0: int
// CHECK-NEXT:         ReturnStmt <31:3>
// CHECK-NEXT:           BinaryExpr <31:67> int +
// CHECK-NEXT:             BinaryExpr <31:47> int +
// CHECK-NEXT:               BinaryExpr <31:38> int +
// CHECK-NEXT:                 BinaryExpr <31:33> int +
// CHECK-NEXT:                   BinaryExpr <31:23> int +
// CHECK-NEXT:                     BinaryExpr <31:13> int +
// CHECK-NEXT:                       IdExpr <31:10> ei: int
// CHECK-NEXT:                       CastExpr <31:15> int
// CHECK-NEXT:                         IdExpr <31:20> ec: char
// CHECK-NEXT:                     CastExpr <31:25> int
// CHECK-NEXT:                       IdExpr <31:30> eu: unsigned int
// CHECK-NEXT:                   CastExpr <31:35> int
// CHECK-NEXT:                     IdExpr <31:35> ep: char
// CHECK-NEXT:                 RecordMemExpr <31:40> ->tag: int
// CHECK-NEXT:                   IdExpr <31:40> h: struct Header*
// CHECK-NEXT:               BinaryExpr <31:57> int !=
// CHECK-NEXT:                 IdExpr <31:50> vp_arr: void*
// CHECK-NEXT:                 IdExpr <31:60> vp_fn: void*
// CHECK-NEXT:             BinaryExpr <31:78> int ==
// CHECK-NEXT:               IdExpr <31:70> vp_null: void*
// CHECK-NEXT:               CastExpr <31:81> void*
// CHECK-NEXT:                 IntConstExpr <31:88> 0: int
// CHECK-EMPTY:
