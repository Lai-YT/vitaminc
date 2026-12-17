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
  __builtin_print(x);
  if (x > 0) {
    return;
  }
  __builtin_print(-x);
}

void* identity_ptr(void* p) {
  return p;
}

int add_one(int x) {
  return x + 1;
}

void print_base(struct Base* b) {
  __builtin_print(b->kind);
  __builtin_print(b->id);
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
  __builtin_print(a.kind);
  __builtin_print(b.kind);

  // Cast through void* and back to struct Base*.
  void* vp = &a;
  struct Base* bp = vp;
  __builtin_print(bp->id);

  // Array decay in cast & void* implicit conversion.
  int nums[3] = {10, 20, 30};
  void* nums_vp = nums;
  int* nums_ip = (int*)nums_vp;
  __builtin_print(nums_ip[2]);

  char msg[4] = "hey";
  char* msg_p = (char*)(void*)msg;
  __builtin_print(msg_p[1]);

  // Function decay in cast & void* round-trip.
  void* fn_vp = (void*)add_one;
  int (*fn_p)(int) = (int (*)(int))identity_ptr(fn_vp);
  __builtin_print(fn_p(41));

  // Void calls, (void) casts, comma and conditional with void.
  log_and_early_return(5);
  log_and_early_return(-7);
  (void)add_one(10);
  (void)log_and_early_return(3);
  int c = (log_and_early_return(4), 77);
  __builtin_print(c);
  (1 ? log_and_early_return(8) : log_and_early_return(-9));

  // Pointer equality between void* and typed pointer.
  __builtin_print(vp == &a);
  __builtin_print((void*)0 == identity_ptr((void*)0));

  return 0;
}
