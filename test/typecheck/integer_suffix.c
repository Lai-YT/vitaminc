// Basic suffixes.
int i = 1;
unsigned int ui = 1U;
long l = 1L;
unsigned long ul = 1UL;
long long ll = 1LL;
unsigned long long ull = 1ULL;

// Valid suffix orderings.
unsigned long ul_reversed = 1LU;
unsigned long long ull_reversed = 1LLU;
unsigned long long ull_mixed_case = 1uLL;

// Unsuffixed decimal constants.
int decimal_int = 2147483647;
long decimal_long = 2147483648;

// Unsigned constants.
unsigned int u_max = 4294967295U;
unsigned long ul_from_u = 4294967296U;
unsigned long long ull_max = 18446744073709551615ULL;

// CHECK: TransUnit <invalid loc>
// CHECK-NEXT:   ExternDecl <2:1>
// CHECK-NEXT:     DeclStmt <2:1>
// CHECK-NEXT:     VarDecl <2:5> i: int
// CHECK-NEXT:       IntConstExpr <2:9> 1: int
// CHECK-NEXT: ExternDecl <3:1>
// CHECK-NEXT:   DeclStmt <3:1>
// CHECK-NEXT:     VarDecl <3:14> ui: unsigned int
// CHECK-NEXT:       IntConstExpr <3:19> 1: unsigned int
// CHECK-NEXT: ExternDecl <4:1>
// CHECK-NEXT:   DeclStmt <4:1>
// CHECK-NEXT:     VarDecl <4:6> l: long
// CHECK-NEXT:       IntConstExpr <4:10> 1: long
// CHECK-NEXT: ExternDecl <5:1>
// CHECK-NEXT:   DeclStmt <5:1>
// CHECK-NEXT:     VarDecl <5:15> ul: unsigned long
// CHECK-NEXT:       IntConstExpr <5:20> 1: unsigned long
// CHECK-NEXT: ExternDecl <6:1>
// CHECK-NEXT:   DeclStmt <6:1>
// CHECK-NEXT:     VarDecl <6:11> ll: long long
// CHECK-NEXT:       IntConstExpr <6:16> 1: long long
// CHECK-NEXT: ExternDecl <7:1>
// CHECK-NEXT:   DeclStmt <7:1>
// CHECK-NEXT:     VarDecl <7:20> ull: unsigned long long
// CHECK-NEXT:       IntConstExpr <7:26> 1: unsigned long long
// CHECK-NEXT: ExternDecl <10:1>
// CHECK-NEXT:   DeclStmt <10:1>
// CHECK-NEXT:     VarDecl <10:15> ul_reversed: unsigned long
// CHECK-NEXT:       IntConstExpr <10:29> 1: unsigned long
// CHECK-NEXT: ExternDecl <11:1>
// CHECK-NEXT:   DeclStmt <11:1>
// CHECK-NEXT:     VarDecl <11:20> ull_reversed: unsigned long long
// CHECK-NEXT:       IntConstExpr <11:35> 1: unsigned long long
// CHECK-NEXT: ExternDecl <12:1>
// CHECK-NEXT:   DeclStmt <12:1>
// CHECK-NEXT:     VarDecl <12:20> ull_mixed_case: unsigned long long
// CHECK-NEXT:       IntConstExpr <12:37> 1: unsigned long long
// CHECK-NEXT: ExternDecl <15:1>
// CHECK-NEXT:   DeclStmt <15:1>
// CHECK-NEXT:     VarDecl <15:5> decimal_int: int
// CHECK-NEXT:       IntConstExpr <15:19> 2147483647: int
// CHECK-NEXT: ExternDecl <16:1>
// CHECK-NEXT:   DeclStmt <16:1>
// CHECK-NEXT:     VarDecl <16:6> decimal_long: long
// CHECK-NEXT:       IntConstExpr <16:21> 2147483648: long
// CHECK-NEXT: ExternDecl <19:1>
// CHECK-NEXT:   DeclStmt <19:1>
// CHECK-NEXT:     VarDecl <19:14> u_max: unsigned int
// CHECK-NEXT:       IntConstExpr <19:22> 4294967295: unsigned int
// CHECK-NEXT: ExternDecl <20:1>
// CHECK-NEXT:   DeclStmt <20:1>
// CHECK-NEXT:     VarDecl <20:15> ul_from_u: unsigned long
// CHECK-NEXT:       IntConstExpr <20:27> 4294967296: unsigned long
// CHECK-NEXT: ExternDecl <21:1>
// CHECK-NEXT:   DeclStmt <21:1>
// CHECK-NEXT:     VarDecl <21:20> ull_max: unsigned long long
// CHECK-NEXT:       IntConstExpr <21:30> 18446744073709551615: unsigned long long
// CHECK-EMPTY:
