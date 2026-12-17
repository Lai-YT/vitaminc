int printf(char*, ...);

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

  printf("%d\n", bd1.date);
  printf("%d\n", bd1.month);
  printf("%d\n", bd1.year);

  bd1.date = bd1.date + 2;
  printf("%d\n", bd1.date);

  struct book {
    int fiction;
    int sci_fi;
    int history;
  } library = {100, 50, 500};

  printf("%d\n", library.fiction);
  printf("%d\n", library.sci_fi);
  printf("%d\n", library.history);

  struct point {
    int x;
    int y;
  } p;
  p.x = 1;
  p.y = 2;
  printf("%d\n", p.x);
  printf("%d\n", p.y);

  struct point* pp;
  pp = &p;
  printf("%d\n", pp->x);
  printf("%d\n", pp->y);
  pp->x = 3;
  pp->y = 4;
  printf("%d\n", pp->x);
  printf("%d\n", pp->y);

  return 0;
}
