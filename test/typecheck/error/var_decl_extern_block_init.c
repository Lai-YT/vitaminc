int main() {
  extern int x = 1;
  return 0;
}

// CHECK: var_decl_extern_block_init.c:2:14: error:   extern int x = 1;
// CHECK:                                                        ^ declaration of block scope identifier with linkage cannot have an initializer
