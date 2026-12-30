int main() {
  char c = 10;
  int i = -5;
  unsigned int u = 20;

  int a1 = c + i;
  unsigned int a2 = c + u;
  unsigned int a3 = i + u;
  int cmp = i < u;
  unsigned int cond = 1 ? c : u;
  int neg_min = -(1 * -2147483648);

  return a1 + (int)a2 + (int)a3 + cmp + (int)cond + neg_min;
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     FuncDecl <1:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <1:12>
// CHECK-NEXT:         DeclStmt <2:3>
// CHECK-NEXT:           VarDecl <2:8> c: char
// CHECK-NEXT:             CastExpr <2:12> char
// CHECK-NEXT:               IntConstExpr <2:12> 10: int
// CHECK-NEXT:         DeclStmt <3:3>
// CHECK-NEXT:           VarDecl <3:7> i: int
// CHECK-NEXT:             UnaryExpr <3:11> int -
// CHECK-NEXT:               IntConstExpr <3:12> 5: int
// CHECK-NEXT:         DeclStmt <4:3>
// CHECK-NEXT:           VarDecl <4:16> u: unsigned int
// CHECK-NEXT:             CastExpr <4:20> unsigned int
// CHECK-NEXT:               IntConstExpr <4:20> 20: int
// CHECK-NEXT:         DeclStmt <6:3>
// CHECK-NEXT:           VarDecl <6:7> a1: int
// CHECK-NEXT:             BinaryExpr <6:14> int +
// CHECK-NEXT:               CastExpr <6:12> int
// CHECK-NEXT:                 IdExpr <6:12> c: char
// CHECK-NEXT:               IdExpr <6:16> i: int
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:16> a2: unsigned int
// CHECK-NEXT:             BinaryExpr <7:23> unsigned int +
// CHECK-NEXT:               CastExpr <7:21> unsigned int
// CHECK-NEXT:                 CastExpr <7:21> int
// CHECK-NEXT:                   IdExpr <7:21> c: char
// CHECK-NEXT:               IdExpr <7:25> u: unsigned int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:16> a3: unsigned int
// CHECK-NEXT:             BinaryExpr <8:23> unsigned int +
// CHECK-NEXT:               CastExpr <8:21> unsigned int
// CHECK-NEXT:                 IdExpr <8:21> i: int
// CHECK-NEXT:               IdExpr <8:25> u: unsigned int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:7> cmp: int
// CHECK-NEXT:             BinaryExpr <9:15> int <
// CHECK-NEXT:               CastExpr <9:13> unsigned int
// CHECK-NEXT:                 IdExpr <9:13> i: int
// CHECK-NEXT:               IdExpr <9:17> u: unsigned int
// CHECK-NEXT:         DeclStmt <10:3>
// CHECK-NEXT:           VarDecl <10:16> cond: unsigned int
// CHECK-NEXT:             CondExpr <10:25> unsigned int
// CHECK-NEXT:               IntConstExpr <10:23> 1: int
// CHECK-NEXT:               CastExpr <10:27> unsigned int
// CHECK-NEXT:                 CastExpr <10:27> int
// CHECK-NEXT:                   IdExpr <10:27> c: char
// CHECK-NEXT:               IdExpr <10:31> u: unsigned int
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           VarDecl <11:7> neg_min: int
// CHECK-NEXT:             CastExpr <11:17> int
// CHECK-NEXT:               UnaryExpr <11:17> unsigned int -
// CHECK-NEXT:                 BinaryExpr <11:21> unsigned int *
// CHECK-NEXT:                   CastExpr <11:19> unsigned int
// CHECK-NEXT:                     IntConstExpr <11:19> 1: int
// CHECK-NEXT:                   UnaryExpr <11:23> unsigned int -
// CHECK-NEXT:                     IntConstExpr <11:24> 2147483648: unsigned int
// CHECK-NEXT:         ReturnStmt <13:3>
// CHECK-NEXT:           BinaryExpr <13:51> int +
// CHECK-NEXT:             BinaryExpr <13:39> int +
// CHECK-NEXT:               BinaryExpr <13:33> int +
// CHECK-NEXT:                 BinaryExpr <13:23> int +
// CHECK-NEXT:                   BinaryExpr <13:13> int +
// CHECK-NEXT:                     IdExpr <13:10> a1: int
// CHECK-NEXT:                     CastExpr <13:15> int
// CHECK-NEXT:                       IdExpr <13:20> a2: unsigned int
// CHECK-NEXT:                   CastExpr <13:25> int
// CHECK-NEXT:                     IdExpr <13:30> a3: unsigned int
// CHECK-NEXT:                 IdExpr <13:35> cmp: int
// CHECK-NEXT:               CastExpr <13:41> int
// CHECK-NEXT:                 IdExpr <13:46> cond: unsigned int
// CHECK-NEXT:             IdExpr <13:53> neg_min: int
// CHECK-EMPTY:
