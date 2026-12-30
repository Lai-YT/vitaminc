int main() {
  int a = 0;
  int a = 0;
  return 0;
}

// CHECK: var_decl_redefinition.c:3:7: error:   int a = 0;
// CHECK:                                           ^ redefinition of 'a'
