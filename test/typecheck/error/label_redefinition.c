int main() {
  goto exit;
exit:
  return 0;
exit:
  return 1;
}

// CHECK: label_redefinition.c:5:1: error: exit:
// CHECK:                                  ^ redefinition of label 'exit'
