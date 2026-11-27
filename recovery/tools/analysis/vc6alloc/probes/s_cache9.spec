extern int g, gx, gy, gz, gw;
struct R { int left, top, right, bottom; };
struct V { R r; int a; void probe(); };
struct W { int pad; R r; void probe(); };
inline int rw(R *r) { return r->right - r->left; }
extern void f1(int); extern void f2(int, int);
== rw0_twice ## rw(&r) twice, r at offset 0
void V::probe() { int a = rw(&r); int b = rw(&r); f2(a, b); } void probe() {}
== rw4_twice_local ## R *q = &r; rw(q) twice
void W::probe() { R *q = &r; int a = rw(q); int b = rw(q); f2(a, b); } void probe() {}
== join_dup2 ## call in one arm, two statements after the join reading g
void probe(int c) { gx = g + 1; if (c) f1(5); gz = g + 2; gw = g * 3; }
== join_dup_ptr ## pointer-based: call in one arm, read after join
void probe(int *p, int c) { gx = *p + 1; if (c) f1(5); gz = *p + 2; }
== join_dup_else ## if/else, call only in the else arm
void probe(int c) { gx = g + 1; if (c) gy = 1; else f1(5); gz = g + 2; }
