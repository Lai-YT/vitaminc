void do_nothing(void) {
  return;
}

void implicit_end(void) {
  int x = 1;
  (void)x;
}

int take_void_ptr(void* p) {
  int* ip = p;
  return *ip;
}

void* ret_void_ptr(int* p) {
  return p;
}

struct Header {
  int tag;
  int len;
};

struct Derived {
  int tag;
  int len;
  char payload[4];
};

int main(void) {
  do_nothing();
  implicit_end();
  (void)do_nothing();

  int x = 42;
  void* vp = &x;
  int* ip = vp;
  if (vp == ip && ip == vp) {
    take_void_ptr(&x);
  }

  char arr[4] = "abc";
  void* arr_vp = arr;
  void* cast_arr = (void*)arr;
  void* cast_fn = (void*)do_nothing;
  void* null_vp = (void*)0;
  (void)arr_vp;
  (void)cast_arr;
  (void)cast_fn;
  (void)null_vp;

  void (*fp)(void) = (void*)0;
  fp = do_nothing;
  fp();

  struct Derived d;
  d.tag = 7;
  d.len = 12;
  struct Header* h = (struct Header*)&d;
  (void)h;

  void* cond_vp = 1 ? (void*)&x : ip;
  (void)cond_vp;

  (do_nothing(), 1);
  (1, do_nothing());
  (1 ? do_nothing() : implicit_end());
  return 0;
}
