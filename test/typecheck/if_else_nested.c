int main() {
  int x = 25;
  int category = 0;

  if (x < 10) {
    if (x < 5) {
      category = 1;
    } else {
      category = 2;
    }
  } else {
    if (x > 20) {
      category = 4;
    } else {
      category = 3;
    }
  }

  if (x < 10)
    if (x < 5)
      category = 1;
    else
      category = 2;
  else
    category = 3;

  return category;
}
