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

void* identity_ptr(void* p) {
  return p;
}

int add_one(int x) {
  return x + 1;
}

void print_base(struct Base* b) {
  printf("%d %d\n", b->kind, b->id);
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

  char msg[4] = "hey";
  char* msg_p = (char*)(void*)msg;
  printf("%d\n", msg_p[1]);

  void* fn_vp = (void*)add_one;
  int (*fn_p)(int) = (int (*)(int))identity_ptr(fn_vp);
  printf("%d\n", fn_p(41));

  int big = 300;
  printf("%d %u\n", (char)big, (unsigned int)-1);

  int null_as_int = (int)(void*)0;
  int* int_as_ptr = (int*)0;
  printf("%d %d\n", null_as_int, int_as_ptr == (void*)0);

  return 0;
}

// CHECK: 1 100
// CHECK-NEXT: 2 200
// CHECK-NEXT: 101
// CHECK-NEXT: 42
// CHECK-NEXT: 44 4294967295
// CHECK-NEXT: 0 1
