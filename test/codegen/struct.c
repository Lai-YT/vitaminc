int main() {
  struct ss;

  struct birth {
    int date;
    int month;
    int year;
  };

  // Compiler will stop initializing elements at index 4 since we only have
  // 3 members defined in `struct birth`.
  struct birth bd1 = {3, 5, 1998, 2000, 2002};

  __builtin_print(bd1.date);
  __builtin_print(bd1.month);
  __builtin_print(bd1.year);

  bd1.date = bd1.date + 2;
  __builtin_print(bd1.date);

  struct book {
    int fiction;
    int sci_fi;
    int history;
  } library = {
    .fiction = 100,
    .sci_fi = 50,
    .history = 500,
  };

  __builtin_print(library.fiction);
  __builtin_print(library.sci_fi);
  __builtin_print(library.history);

  struct point {
    int x;
    int y;
  } p;
  p.x = 1;
  p.y = 2;
  __builtin_print(p.x);
  __builtin_print(p.y);

  struct point *pp;
  pp = &p;
  __builtin_print(pp->x);
  __builtin_print(pp->y);
  pp->x = 3;
  pp->y = 4;
  __builtin_print(pp->x);
  __builtin_print(pp->y);

  return 0;
}
