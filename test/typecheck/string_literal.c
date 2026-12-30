char* gp = "global";
char ga[] = "abc";

int main() {
  char* lp = "local";
  char la[] = "hi";
  char la2[5] = {"yo"};
  int sz = sizeof("test");
  char c = "abc"[1];
  return 0;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       VarDecl <1:7> gp: char*
// CHECK-NEXT:         CastExpr <1:12> char*
// CHECK-NEXT:           StrLiteralExpr <1:12> "global": char[7]
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:       VarDecl <2:6> ga: char[4]
// CHECK-NEXT:         StrLiteralExpr <2:13> "abc": char[4]
// CHECK-NEXT:   ExternDecl <4:1>
// CHECK-NEXT:     FuncDecl <4:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <4:12>
// CHECK-NEXT:         DeclStmt <5:3>
// CHECK-NEXT:           VarDecl <5:9> lp: char*
// CHECK-NEXT:             CastExpr <5:14> char*
// CHECK-NEXT:               StrLiteralExpr <5:14> "local": char[6]
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:8> la: char[3]
// CHECK-NEXT:             StrLiteralExpr <6:15> "hi": char[3]
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:8> la2: char[5]
// CHECK-NEXT:             InitListExpr <7:17> char[5]
// CHECK-NEXT:               StrLiteralExpr <7:18> "yo": char[3]
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:7> sz: int
// CHECK-NEXT:             CastExpr <8:12> int
// CHECK-NEXT:               UnaryExpr <8:12> unsigned int sizeof
// CHECK-NEXT:                 StrLiteralExpr <8:19> "test": char[5]
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:8> c: char
// CHECK-NEXT:             ArrSubExpr <9:12> char
// CHECK-NEXT:               CastExpr <9:12> char*
// CHECK-NEXT:                 StrLiteralExpr <9:12> "abc": char[4]
// CHECK-NEXT:               IntConstExpr <9:18> 1: int
// CHECK-NEXT:         ReturnStmt <10:3>
// CHECK-NEXT:           IntConstExpr <10:10> 0: int
// CHECK-EMPTY:
