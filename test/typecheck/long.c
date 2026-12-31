long g_l = 3000000000;
unsigned long g_ul = 3000000000;
long long g_ll = -3000000000;
unsigned long long g_ull = 5000000000;

int main(void) {
  long int l1 = 1;
  signed long int l2 = 2;
  unsigned long int ul1 = 3;
  long long int ll1 = 4;
  signed long long int ll2 = 5;
  unsigned long long int ull1 = 6;

  /* Usual arithmetic conversions */
  unsigned long c1 = (unsigned int)1 + l1; /* long (signed, size 8 > 4) */
  long c2 = l1 + ll1;                      /* long long (rank 4 > 3) */
  unsigned long c3 = l1 + ul1;             /* unsigned long */
  unsigned long long c4 = ul1 + ll1;       /* unsigned long long */

  return (int)(l1 + l2 + ul1 + ll1 + ll2 + ull1 + c1 + c2 + c3 + c4);
}

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <1:1>
// CHECK-NEXT:     DeclStmt <1:1>
// CHECK-NEXT:       VarDecl <1:6> g_l: long
// CHECK-NEXT:         IntConstExpr <1:12> 3000000000: long
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:       VarDecl <2:15> g_ul: unsigned long
// CHECK-NEXT:         CastExpr <2:22> unsigned long
// CHECK-NEXT:           IntConstExpr <2:22> 3000000000: long
// CHECK-NEXT:   ExternDecl <3:1>
// CHECK-NEXT:     DeclStmt <3:1>
// CHECK-NEXT:       VarDecl <3:11> g_ll: long long
// CHECK-NEXT:         CastExpr <3:18> long long
// CHECK-NEXT:           UnaryExpr <3:18> long -
// CHECK-NEXT:             IntConstExpr <3:19> 3000000000: long
// CHECK-NEXT:   ExternDecl <4:1>
// CHECK-NEXT:     DeclStmt <4:1>
// CHECK-NEXT:       VarDecl <4:20> g_ull: unsigned long long
// CHECK-NEXT:         CastExpr <4:28> unsigned long long
// CHECK-NEXT:           IntConstExpr <4:28> 5000000000: long
// CHECK-NEXT:   ExternDecl <6:1>
// CHECK-NEXT:     FuncDecl <6:5> main: int () definition
// CHECK-NEXT:       CompoundStmt <6:16>
// CHECK-NEXT:         DeclStmt <7:3>
// CHECK-NEXT:           VarDecl <7:12> l1: long
// CHECK-NEXT:             CastExpr <7:17> long
// CHECK-NEXT:               IntConstExpr <7:17> 1: int
// CHECK-NEXT:         DeclStmt <8:3>
// CHECK-NEXT:           VarDecl <8:19> l2: long
// CHECK-NEXT:             CastExpr <8:24> long
// CHECK-NEXT:               IntConstExpr <8:24> 2: int
// CHECK-NEXT:         DeclStmt <9:3>
// CHECK-NEXT:           VarDecl <9:21> ul1: unsigned long
// CHECK-NEXT:             CastExpr <9:27> unsigned long
// CHECK-NEXT:               IntConstExpr <9:27> 3: int
// CHECK-NEXT:         DeclStmt <10:3>
// CHECK-NEXT:           VarDecl <10:17> ll1: long long
// CHECK-NEXT:             CastExpr <10:23> long long
// CHECK-NEXT:               IntConstExpr <10:23> 4: int
// CHECK-NEXT:         DeclStmt <11:3>
// CHECK-NEXT:           VarDecl <11:24> ll2: long long
// CHECK-NEXT:             CastExpr <11:30> long long
// CHECK-NEXT:               IntConstExpr <11:30> 5: int
// CHECK-NEXT:         DeclStmt <12:3>
// CHECK-NEXT:           VarDecl <12:26> ull1: unsigned long long
// CHECK-NEXT:             CastExpr <12:33> unsigned long long
// CHECK-NEXT:               IntConstExpr <12:33> 6: int
// CHECK-NEXT:         DeclStmt <15:3>
// CHECK-NEXT:           VarDecl <15:17> c1: unsigned long
// CHECK-NEXT:             CastExpr <15:38> unsigned long
// CHECK-NEXT:               BinaryExpr <15:38> long +
// CHECK-NEXT:                 CastExpr <15:22> long
// CHECK-NEXT:                   CastExpr <15:22> unsigned int
// CHECK-NEXT:                     IntConstExpr <15:36> 1: int
// CHECK-NEXT:                 IdExpr <15:40> l1: long
// CHECK-NEXT:         DeclStmt <16:3>
// CHECK-NEXT:           VarDecl <16:8> c2: long
// CHECK-NEXT:             CastExpr <16:16> long
// CHECK-NEXT:               BinaryExpr <16:16> long long +
// CHECK-NEXT:                 CastExpr <16:13> long long
// CHECK-NEXT:                   IdExpr <16:13> l1: long
// CHECK-NEXT:                 IdExpr <16:18> ll1: long long
// CHECK-NEXT:         DeclStmt <17:3>
// CHECK-NEXT:           VarDecl <17:17> c3: unsigned long
// CHECK-NEXT:             BinaryExpr <17:25> unsigned long +
// CHECK-NEXT:               CastExpr <17:22> unsigned long
// CHECK-NEXT:                 IdExpr <17:22> l1: long
// CHECK-NEXT:               IdExpr <17:27> ul1: unsigned long
// CHECK-NEXT:         DeclStmt <18:3>
// CHECK-NEXT:           VarDecl <18:22> c4: unsigned long long
// CHECK-NEXT:             BinaryExpr <18:31> unsigned long long +
// CHECK-NEXT:               CastExpr <18:27> unsigned long long
// CHECK-NEXT:                 IdExpr <18:27> ul1: unsigned long
// CHECK-NEXT:               CastExpr <18:33> unsigned long long
// CHECK-NEXT:                 IdExpr <18:33> ll1: long long
// CHECK-NEXT:         ReturnStmt <20:3>
// CHECK-NEXT:           CastExpr <20:10> int
// CHECK-NEXT:             BinaryExpr <20:64> unsigned long long +
// CHECK-NEXT:               BinaryExpr <20:59> unsigned long long +
// CHECK-NEXT:                 BinaryExpr <20:54> unsigned long long +
// CHECK-NEXT:                   BinaryExpr <20:49> unsigned long long +
// CHECK-NEXT:                     BinaryExpr <20:42> unsigned long long +
// CHECK-NEXT:                       BinaryExpr <20:36> unsigned long long +
// CHECK-NEXT:                         BinaryExpr <20:30> unsigned long long +
// CHECK-NEXT:                           CastExpr <20:24> unsigned long long
// CHECK-NEXT:                             BinaryExpr <20:24> unsigned long +
// CHECK-NEXT:                               CastExpr <20:19> unsigned long
// CHECK-NEXT:                                 BinaryExpr <20:19> long +
// CHECK-NEXT:                                   IdExpr <20:16> l1: long
// CHECK-NEXT:                                   IdExpr <20:21> l2: long
// CHECK-NEXT:                               IdExpr <20:26> ul1: unsigned long
// CHECK-NEXT:                           CastExpr <20:32> unsigned long long
// CHECK-NEXT:                             IdExpr <20:32> ll1: long long
// CHECK-NEXT:                         CastExpr <20:38> unsigned long long
// CHECK-NEXT:                           IdExpr <20:38> ll2: long long
// CHECK-NEXT:                       IdExpr <20:44> ull1: unsigned long long
// CHECK-NEXT:                     CastExpr <20:51> unsigned long long
// CHECK-NEXT:                       IdExpr <20:51> c1: unsigned long
// CHECK-NEXT:                   CastExpr <20:56> unsigned long long
// CHECK-NEXT:                     IdExpr <20:56> c2: long
// CHECK-NEXT:                 CastExpr <20:61> unsigned long long
// CHECK-NEXT:                   IdExpr <20:61> c3: unsigned long
// CHECK-NEXT:               IdExpr <20:66> c4: unsigned long long
// CHECK-EMPTY:
