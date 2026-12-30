int main() {
  return a;
}

// CHECK: id_undeclared.c:2:10: error:   return a;
// CHECK:                                       ^ 'a' undeclared
