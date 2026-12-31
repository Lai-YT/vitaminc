int printf(char*, ...);

struct S;
struct S* global_s;

struct S {
  int x;
  int y;
};

struct S* identity(struct S* p) {
  return p;
}

struct Implicit* imp;
struct Implicit {
  int val;
};

union U;
union U* up;
union U {
  int a;
  char b;
};

int main(void) {
  struct S s = {10, 20};
  global_s = &s;
  // CHECK: 10 20
  printf("%d %d\n", global_s->x, identity(global_s)->y);
  // CHECK-NEXT: 8
  printf("%d\n", sizeof(*global_s));

  struct Implicit i = {42};
  imp = &i;
  // CHECK-NEXT: 42
  printf("%d\n", (*imp).val);

  struct Node;
  struct Node* early;
  struct List {
    struct Node* head;
  };
  struct Node {
    int v;
    struct Node* next;
  };
  struct Node two = {2};
  struct Node one = {1, &two};
  early = &one;
  struct List l = {&one};
  // CHECK-NEXT: 1 1 2
  printf("%d %d %d\n", early->v, l.head->v, l.head->next->v);

  union U u = {99};
  up = &u;
  // CHECK-NEXT: 99
  printf("%d\n", up->a);

  return 0;
}
