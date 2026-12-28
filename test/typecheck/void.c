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
  (void)arr_vp;

  void (*fp)(void) = (void*)0;
  fp = do_nothing;
  fp();

  void* cond_vp = 1 ? (void*)&x : ip;
  (void)cond_vp;

  (do_nothing(), 1);
  (1, do_nothing());
  (1 ? do_nothing() : implicit_end());
  return 0;
}
