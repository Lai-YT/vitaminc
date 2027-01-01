int printf(char*, ...);

struct Container {
  struct Position {
    int x;
    int y;
  } position;

  union Payload {
    int integer;
    char bytes[4];
  } payload;

  enum Kind {
    KIND_FIRST = 4,
    KIND_SECOND,
  } kind;
};

struct Container global_container = {{12, 13}, {14}, KIND_SECOND};
struct Position global_position = {20, 21};
enum Kind global_kind = KIND_FIRST;

int main(void) {
  struct Container local_container = {{6, 7}, {8}, KIND_FIRST};
  // CHECK: 6 7 8 4
  printf("%d %d %d %d\n", local_container.position.x,
         local_container.position.y, local_container.payload.integer,
         local_container.kind);
  // CHECK-NEXT: 12 13 14 5
  printf("%d %d %d %d\n", global_container.position.x,
         global_container.position.y, global_container.payload.integer,
         global_container.kind);
  // CHECK-NEXT: 20 21 4
  printf("%d %d %d\n", global_position.x, global_position.y, global_kind);

  local_container.payload.integer = 9;
  // CHECK-NEXT: 9
  printf("%d\n", local_container.payload.integer);
  return 0;
}
