extern int g, gx, gy, gz;
struct S { int a, b, c; };
extern S gS, gT[100];
extern void f2(int, int); extern void f3(int, int, int);
== push_ptr ## two complex args reading p->a: does the first push kill p->a?
void probe(S *p) { f2(p->a * 3 + p->b, p->a * 5 + p->c); }
== push_glob ## same with a global struct
void probe() { f2(gS.a * 3 + gS.b, gS.a * 5 + gS.c); }
== push_idx ## same with gT[i]
void probe(int i) { f2(gT[i].a * 3 + gT[i].b, gT[i].a * 5 + gT[i].c); }
== push_three ## three args, p->a in all
void probe(S *p) { f3(p->a * 3 + p->b, p->a * 5 + p->c, p->a * 7 + p->b); }
== push_leafs ## p->a leaf args
void probe(S *p) { f3(p->a, p->b, p->a); }
== push_leafsum ## p->a + 1 args
void probe(S *p) { f3(p->a + 1, p->b, p->a + 2); }
