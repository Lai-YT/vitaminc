int printf(char*, ...);

struct Date {
  int year;
  int month;
  int day;
};

struct Point {
  int x;
  int y;
};

int main(void) {
  struct Date d = {2025, 12, 28};
  // CHECK: 2025-12-28
  printf("%d-%d-%d\n", d.year, d.month, d.day);

  struct Point p_partial = {1};
  // CHECK-NEXT: 1 0
  printf("%d %d\n", p_partial.x, p_partial.y);

  struct Point p;
  p.x = 1;
  p.y = 2;
  // CHECK-NEXT: 1 2
  printf("%d %d\n", p.x, p.y);

  struct Point* pp = &p;
  pp->x = 3;
  pp->y = 4;
  // CHECK-NEXT: 3 4
  printf("%d %d\n", pp->x, pp->y);

  struct Node {
    int v;
    struct Node* next;
  };
  struct Node three = {3};
  struct Node two = {2, &three};
  struct Node one = {1, &two};
  struct Node* np = &one;
  // CHECK-NEXT: 1
  printf("%d\n", np->v);
  np = np->next;
  // CHECK-NEXT: 2
  printf("%d\n", np->v);
  np = np->next;
  // CHECK-NEXT: 3
  printf("%d\n", np->v);

  return 0;
}
