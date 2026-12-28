struct Header {
  int tag;
  int len;
};

struct Derived {
  int tag;
  int len;
  char payload[4];
};

void helper(void) {}

int main() {
  unsigned int u = 20;
  char ec = (char)300;
  unsigned int eu = (unsigned int)-1;
  int ei = (int)u;
  char ep = (char)(int)&ec;

  struct Derived d;
  d.tag = 7;
  d.len = 12;
  struct Header* h = (struct Header*)&d;

  char arr[4] = "abc";
  void* vp_arr = (void*)arr;
  void* vp_fn = (void*)helper;
  void* vp_null = (void*)0;

  return ei + (int)ec + (int)eu + ep + h->tag + (vp_arr != vp_fn) + (vp_null == (void*)0);
}
