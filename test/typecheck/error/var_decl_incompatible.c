struct s {
  int x;
};

int main() {
  struct s s;
  int b = s;
  return 0;
}

// CHECK: var_decl_incompatible.c:7:11: error:   int b = s;
// CHECK:                                                ^ initializing 'int' with an expression of incompatible type 'struct s'
