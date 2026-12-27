int main() {
  int a = 4;
  int b = a == 4 ? 2 : 3;

  void* vp;
  int* p;
  0 ? vp : p;
  0 ? p : vp;
  0 ? vp : 0;
  0 ? 0 : vp;
  0 ? vp : (int*)0;
  0 ? (int*)0 : vp;
  0 ? p : 0;
  0 ? 0 : p;
  0 ? p : (void*)0;
  0 ? (void*)0 : p;
  return 0;
}
