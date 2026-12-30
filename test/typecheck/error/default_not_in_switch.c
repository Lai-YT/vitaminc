int main() {
  default:
    return 0;
}

// CHECK: default_not_in_switch.c:2:3: error:   default:
// CHECK:                                       ^ 'default' label not within a switch statement
