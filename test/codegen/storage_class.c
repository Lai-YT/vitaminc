int printf(char*, ...);

int g1;
int g2 = 10;
extern int g2;

static int sg1;
static int sg2 = 20;
extern int sg2;

extern int arr[];
int arr[3] = {1, 2, 3};

static int helper(int x) {
  return x + 1;
}

int counter_a() {
  static int count;
  count = count + 1;
  return count;
}

int counter_b() {
  static int count = 100;
  count = count + 2;
  {
    static int count = 10;
    count = count + 5;
  }
  return count;
}

int main() {
  printf("%d %d\n", g1, g2);
  printf("%d %d\n", sg1, sg2);
  printf("%d %d %d\n", arr[0], arr[1], arr[2]);
  printf("%d\n", helper(41));

  printf("%d %d\n", counter_a(), counter_a());
  printf("%d %d\n", counter_b(), counter_b());

  {
    extern int sg2;
    extern int g1;
    g1 = 7;
    printf("%d %d\n", sg2, g1);
  }
  return 0;
}

// CHECK: 0 10
// CHECK-NEXT: 0 20
// CHECK-NEXT: 1 2 3
// CHECK-NEXT: 42
// CHECK-NEXT: 1 2
// CHECK-NEXT: 102 104
// CHECK-NEXT: 20 7
