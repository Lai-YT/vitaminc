int printf(char*, ...);

struct Base {
  int kind;
  int id;
};

struct DerivedA {
  int kind;
  int id;
  int extra_a;
};

struct DerivedB {
  int kind;
  int id;
  char tag[4];
};

void set_kind(void* obj, int kind) {
  struct Base* base = obj;
  base->kind = kind;
}

void log_and_early_return(int x) {
  printf("%d\n", x);
  if (x > 0) {
    return;
  }
  printf("%d\n", -x);
}

void* identity_ptr(void* p) {
  return p;
}

int add_one(int x) {
  return x + 1;
}

void print_base(struct Base* b) {
  printf("%d\n", b->kind);
  printf("%d\n", b->id);
}

int main(void) {
  struct DerivedA a;
  a.kind = 1;
  a.id = 100;
  a.extra_a = 999;

  struct DerivedB b;
  b.kind = 2;
  b.id = 200;
  b.tag[0] = 'B';
  b.tag[1] = '\0';

  print_base((struct Base*)&a);
  print_base((struct Base*)&b);

  set_kind(&a, 11);
  set_kind(&b, 22);
  printf("%d\n", a.kind);
  printf("%d\n", b.kind);

  // Cast through void* and back to struct Base*.
  void* vp = &a;
  struct Base* bp = vp;
  printf("%d\n", bp->id);

  // Array decay in cast & void* implicit conversion.
  int nums[3] = {10, 20, 30};
  void* nums_vp = nums;
  int* nums_ip = (int*)nums_vp;
  printf("%d\n", nums_ip[2]);

  char msg[4] = "hey";
  char* msg_p = (char*)(void*)msg;
  printf("%d\n", msg_p[1]);

  // Function decay in cast & void* round-trip.
  void* fn_vp = (void*)add_one;
  int (*fn_p)(int) = (int (*)(int))identity_ptr(fn_vp);
  printf("%d\n", fn_p(41));

  // Void calls, (void) casts, comma and conditional with void.
  log_and_early_return(5);
  log_and_early_return(-7);
  (void)add_one(10);
  (void)log_and_early_return(3);
  int c = (log_and_early_return(4), 77);
  printf("%d\n", c);
  (1 ? log_and_early_return(8) : log_and_early_return(-9));

  // Pointer equality between void* and typed pointer.
  printf("%d\n", vp == &a);
  printf("%d\n", (void*)0 == identity_ptr((void*)0));

  return 0;
}
