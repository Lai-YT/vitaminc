int main() {
  case 1:
    return 1;
}

// CHECK: case_not_in_switch.c:2:3: error:   case 1:
// CHECK:                                    ^ 'case' statement not in switch statement
