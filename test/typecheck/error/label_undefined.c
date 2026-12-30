int main() {
  goto exit;
  return 0;
}

// CHECK: label_undefined.c:2:3: error:   goto exit;
// CHECK:                                 ^ label 'exit' used but not defined
