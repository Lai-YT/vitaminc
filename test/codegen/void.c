int printf(char*, ...);

struct Header {
  int kind;
  int id;
};

void set_kind(void* obj, int kind) {
  struct Header* hdr = obj;
  hdr->kind = kind;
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

int main(void) {
  struct Header h = {1, 100};
  set_kind(&h, 11);
  printf("%d %d\n", h.kind, h.id);

  void* vp = &h;
  struct Header* hp = vp;
  printf("%d\n", hp->id);

  int nums[3] = {10, 20, 30};
  void* nums_vp = nums;
  int* nums_ip = nums_vp;
  printf("%d\n", nums_ip[2]);

  log_and_early_return(5);
  log_and_early_return(-7);
  (void)add_one(10);
  (void)log_and_early_return(3);
  int c = (log_and_early_return(4), 77);
  printf("%d\n", c);
  (1 ? log_and_early_return(8) : log_and_early_return(-9));

  printf("%d\n", vp == &h);
  printf("%d\n", (void*)0 == identity_ptr((void*)0));

  return 0;
}

// CHECK: 11 100
// CHECK-NEXT: 100
// CHECK-NEXT: 30
// CHECK-NEXT: 5
// CHECK-NEXT: -7
// CHECK-NEXT: 7
// CHECK-NEXT: 3
// CHECK-NEXT: 4
// CHECK-NEXT: 77
// CHECK-NEXT: 8
// CHECK-NEXT: 1
// CHECK-NEXT: 1
