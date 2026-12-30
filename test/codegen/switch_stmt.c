int printf(char*, ...);

int dispatch(int op, int sub) {
  int res = 0;
  switch (op) {
    case 1:
      res = 10;
      break;
    case 2:
      switch (sub) {
        case 0:
          res = 20;
          break;
        default:
          res = 21;
          break;
      }
      break;
    default:
      res = 100;
      /* fallthrough */
    case 3:
      res = res + 30;
      break;
  }
  return res;
}

int no_default(int x) {
  int res = -1;
  switch (x) {
    case 1:
      res = 10;
      break;
    case 2:
      res = 20;
      break;
  }
  return res;
}

int main(void) {
  printf("%d %d %d %d %d\n",
         dispatch(1, 0),
         dispatch(2, 0),
         dispatch(2, 5),
         dispatch(3, 0),
         dispatch(9, 0));
  printf("%d %d\n", no_default(2), no_default(99));
  return 0;
}

// CHECK: 10 20 21 30 130
// CHECK-NEXT: 20 -1
