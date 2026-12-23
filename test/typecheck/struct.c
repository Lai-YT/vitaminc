int main() {
  // forward declaration
  struct ss;

  struct birth {
    int date;
    int month;
    int year;
  };

  struct /* unnamed */ {
    int quarter;
    int dime;
    int penny;
  } s;

  struct birth bd = {1, 1, 1995};

  struct birth a, *b, c[3];

  bd.date;

  struct animal {
    int lion;
    int tiger;
    int giraffe;
  } zoo;

  struct book {
    int fiction;
    int sci_fi;
    int history;
  } library = {100, 50, 500};

  struct {
    int x;
    int y;
  } p1;
  p1.x = 1;
  p1.y = 1;

  struct {
    int x, y;
  } p2 = {2, 2};

  return 0;
}
