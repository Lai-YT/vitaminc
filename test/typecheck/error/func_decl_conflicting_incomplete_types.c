struct S;

void foo(struct S*);
/* no confict */
void foo(struct S*);

struct U;

/* conflict */
void foo(struct U*) {}
