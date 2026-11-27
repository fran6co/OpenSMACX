extern volatile int va, vb, vc, vd; extern int ga, gb, gc, gd, ge, gf, gg, gz;
extern void f1(int); extern void f2(int, int); extern void f3(int, int, int); extern void f4(int, int, int, int);
struct S { int a, b, c, d; }; extern S *gps;
== uses_a2_b3 ## uses order: b eax, a ecx ; def order: a eax, b ecx
void probe() { int a = va; int b = vb; gc = a; gd = a; ge = b; gf = b; gg = b; }
== uses_a3_b2 ## both: a eax, b ecx
void probe() { int a = va; int b = vb; gc = a; gd = a; gz = a; ge = b; gf = b; }
== uses_a2_b3_primed
void probe() { gz = va + 1; int a = va; int b = vb; gc = a; gd = a; ge = b; gf = b; gg = b; }
== uses_a2_b4
void probe() { int a = va; int b = vb; gc = a; gd = a; ge = b; gf = b; gg = b; gz = b; }
== args3
void probe() { f3(ga, gb, gc); }
== args3p
void probe(S *p) { f3(p->a, p->b, p->c); }
== args4p_primed
void probe(S *p) { gz = va + 1; f4(p->a, p->b, p->c, p->d); }
== args3p_mixed
void probe(S *p, int k) { f3(p->a + k, p->b, p->c + 1); }
