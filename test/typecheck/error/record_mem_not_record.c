int main() {
  int a = 1;
  a.x = 2;
  return 0;
}

// CHECK: record_mem_not_record.c:3:3: error:   a.x = 2;
// CHECK:                                       ^ member reference base type 'int' is not a structure or union
