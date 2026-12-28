int classify(int x) {
  int result = 0;
  if (x > 0)
    result = 1;

  if (x < 0) {
    result = -1;
  } else {
    result = result + 1;
  }

  if (x == 0)
    return 0;
  else
    return result;
}

int main() {
  return classify(2);
}
