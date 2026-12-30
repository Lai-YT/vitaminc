void do_nothing(void) {
  return;
}

void implicit_end(void) {
  int x = 1;
  (void)x;
}

int take_void_ptr(void* p) {
  int* ip = p;
  return *ip;
}

void* ret_void_ptr(int* p) {
  return p;
}

int main(void) {
  do_nothing();
  implicit_end();
  (void)do_nothing();

  int x = 42;
  void* vp = &x;
  int* ip = vp;
  if (vp == ip && ip == vp) {
    take_void_ptr(&x);
  }

  char arr[4] = "abc";
  void* arr_vp = arr;
  (void)arr_vp;

  void (*fp)(void) = (void*)0;
  fp = do_nothing;
  fp();

  void* cond_vp = 1 ? (void*)&x : ip;
  (void)cond_vp;

  (do_nothing(), 1);
  (1, do_nothing());
  (1 ? do_nothing() : implicit_end());
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:6> do_nothing: void () definition
// CHECK-NEXT:       CompoundStmt <1:23>
// CHECK-NEXT:         ReturnStmt <2:3>
// CHECK-NEXT:   ExternDecl <5:1>
// CHECK-NEXT:     FuncDecl <5:6> implicit_end: void () definition
// CHECK-NEXT:       CompoundStmt <5:25>
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> x: int
// CHECK-NEXT:             IntConstExpr <6:11> 1: int
// CHECK-NEXT:         ExprStmt <7:3>
// CHECK-NEXT:           CastExpr <7:3> void
// CHECK-NEXT:             IdExpr <7:9> x: int
// CHECK-NEXT:   ExternDecl <10:1>
// CHECK-NEXT:     FuncDecl <10:5> take_void_ptr: int (void*) definition
// CHECK-NEXT:       Param <10:25> p: void*
// CHECK-NEXT:       CompoundStmt <10:28>
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           VarDecl <11:8> ip: int*
// CHECK-NEXT:             CastExpr <11:13> int*
// CHECK-NEXT:               IdExpr <11:13> p: void*
// CHECK-NEXT:         ReturnStmt <12:3>
// CHECK-NEXT:           UnaryExpr <12:10> int *
// CHECK-NEXT:             IdExpr <12:11> ip: int*
// CHECK-NEXT:   ExternDecl <15:1>
// CHECK-NEXT:     FuncDecl <15:7> ret_void_ptr: void* (int*) definition
// CHECK-NEXT:       Param <15:25> p: int*
// CHECK-NEXT:       CompoundStmt <15:28>
// CHECK-NEXT:         ReturnStmt <16:3>
// CHECK-NEXT:           CastExpr <16:10> void*
// CHECK-NEXT:             IdExpr <16:10> p: int*
// CHECK-NEXT:   ExternDecl <19:1>
// CHECK-NEXT:     FuncDecl <19:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <19:16>
// CHECK-NEXT:         ExprStmt <20:3>
// CHECK-NEXT:           FuncCallExpr <20:3> void
// CHECK-NEXT:             CastExpr <20:3> void (*)()
// CHECK-NEXT:               IdExpr <20:3> do_nothing: void ()
// CHECK-NEXT:         ExprStmt <21:3>
// CHECK-NEXT:           FuncCallExpr <21:3> void
// CHECK-NEXT:             CastExpr <21:3> void (*)()
// CHECK-NEXT:               IdExpr <21:3> implicit_end: void ()
// CHECK-NEXT:         ExprStmt <22:3>
// CHECK-NEXT:           CastExpr <22:3> void
// CHECK-NEXT:             FuncCallExpr <22:9> void
// CHECK-NEXT:               CastExpr <22:9> void (*)()
// CHECK-NEXT:                 IdExpr <22:9> do_nothing: void ()
// CHECK-NEXT:         DeclStmt <24:3>
// CHECK-NEXT:           VarDecl <24:7> x: int
// CHECK-NEXT:             IntConstExpr <24:11> 42: int
// CHECK-NEXT:         DeclStmt <25:3>
// CHECK-NEXT:           VarDecl <25:9> vp: void*
// CHECK-NEXT:             CastExpr <25:14> void*
// CHECK-NEXT:               UnaryExpr <25:14> int* &
// CHECK-NEXT:                 IdExpr <25:15> x: int
// CHECK-NEXT:         DeclStmt <26:3>
// CHECK-NEXT:           VarDecl <26:8> ip: int*
// CHECK-NEXT:             CastExpr <26:13> int*
// CHECK-NEXT:               IdExpr <26:13> vp: void*
// CHECK-NEXT:         IfStmt <27:3>
// CHECK-NEXT:           BinaryExpr <27:16> int &&
// CHECK-NEXT:             BinaryExpr <27:10> int ==
// CHECK-NEXT:               IdExpr <27:7> vp: void*
// CHECK-NEXT:               IdExpr <27:13> ip: int*
// CHECK-NEXT:             BinaryExpr <27:22> int ==
// CHECK-NEXT:               IdExpr <27:19> ip: int*
// CHECK-NEXT:               IdExpr <27:25> vp: void*
// CHECK-NEXT:           // Then
// CHECK-NEXT:           CompoundStmt <27:29>
// CHECK-NEXT:             ExprStmt <28:5>
// CHECK-NEXT:               FuncCallExpr <28:5> int
// CHECK-NEXT:                 CastExpr <28:5> int (*)(void*)
// CHECK-NEXT:                   IdExpr <28:5> take_void_ptr: int (void*)
// CHECK-NEXT:                 UnaryExpr <28:19> int* &
// CHECK-NEXT:                   IdExpr <28:20> x: int
// CHECK-NEXT:         DeclStmt <31:3>
// CHECK-NEXT:           VarDecl <31:8> arr: char[4]
// CHECK-NEXT:             StrLiteralExpr <31:17> "abc": char[4]
// CHECK-NEXT:         DeclStmt <32:3>
// CHECK-NEXT:           VarDecl <32:9> arr_vp: void*
// CHECK-NEXT:             CastExpr <32:18> void*
// CHECK-NEXT:               CastExpr <32:18> char*
// CHECK-NEXT:                 IdExpr <32:18> arr: char[4]
// CHECK-NEXT:         ExprStmt <33:3>
// CHECK-NEXT:           CastExpr <33:3> void
// CHECK-NEXT:             IdExpr <33:9> arr_vp: void*
// CHECK-NEXT:         DeclStmt <35:3>
// CHECK-NEXT:           VarDecl <35:10> fp: void (*)()
// CHECK-NEXT:             CastExpr <35:22> void (*)()
// CHECK-NEXT:               CastExpr <35:22> void*
// CHECK-NEXT:                 IntConstExpr <35:29> 0: int
// CHECK-NEXT:         ExprStmt <36:3>
// CHECK-NEXT:           SimpleAssignmentExpr <36:6> void (*)()
// CHECK-NEXT:             IdExpr <36:3> fp: void (*)()
// CHECK-NEXT:             CastExpr <36:8> void (*)()
// CHECK-NEXT:               IdExpr <36:8> do_nothing: void ()
// CHECK-NEXT:         ExprStmt <37:3>
// CHECK-NEXT:           FuncCallExpr <37:3> void
// CHECK-NEXT:             IdExpr <37:3> fp: void (*)()
// CHECK-NEXT:         DeclStmt <39:3>
// CHECK-NEXT:           VarDecl <39:9> cond_vp: void*
// CHECK-NEXT:             CondExpr <39:21> void*
// CHECK-NEXT:               IntConstExpr <39:19> 1: int
// CHECK-NEXT:               CastExpr <39:23> void*
// CHECK-NEXT:                 UnaryExpr <39:30> int* &
// CHECK-NEXT:                   IdExpr <39:31> x: int
// CHECK-NEXT:               CastExpr <39:35> void*
// CHECK-NEXT:                 IdExpr <39:35> ip: int*
// CHECK-NEXT:         ExprStmt <40:3>
// CHECK-NEXT:           CastExpr <40:3> void
// CHECK-NEXT:             IdExpr <40:9> cond_vp: void*
// CHECK-NEXT:         ExprStmt <42:3>
// CHECK-NEXT:           BinaryExpr <42:16> int ,
// CHECK-NEXT:             FuncCallExpr <42:4> void
// CHECK-NEXT:               CastExpr <42:4> void (*)()
// CHECK-NEXT:                 IdExpr <42:4> do_nothing: void ()
// CHECK-NEXT:             IntConstExpr <42:18> 1: int
// CHECK-NEXT:         ExprStmt <43:3>
// CHECK-NEXT:           BinaryExpr <43:5> void ,
// CHECK-NEXT:             IntConstExpr <43:4> 1: int
// CHECK-NEXT:             FuncCallExpr <43:7> void
// CHECK-NEXT:               CastExpr <43:7> void (*)()
// CHECK-NEXT:                 IdExpr <43:7> do_nothing: void ()
// CHECK-NEXT:         ExprStmt <44:3>
// CHECK-NEXT:           CondExpr <44:6> void
// CHECK-NEXT:             IntConstExpr <44:4> 1: int
// CHECK-NEXT:             FuncCallExpr <44:8> void
// CHECK-NEXT:               CastExpr <44:8> void (*)()
// CHECK-NEXT:                 IdExpr <44:8> do_nothing: void ()
// CHECK-NEXT:             FuncCallExpr <44:23> void
// CHECK-NEXT:               CastExpr <44:23> void (*)()
// CHECK-NEXT:                 IdExpr <44:23> implicit_end: void ()
// CHECK-NEXT:         ReturnStmt <45:3>
// CHECK-NEXT:           IntConstExpr <45:10> 0: int
// CHECK-EMPTY:
