extern int g, gx, gy, gz;
struct R { int left, top, right, bottom; };
struct W { int pad; R r; int a, b; void probe(); };
struct V { R r; void probe(); };
extern R gr;
extern void f2(int, int); extern void f3(int, int, int);
== this_sub ## b - a twice (this members)
void W::probe() { f2(b - a, b - a); } void probe() {}
== this_add ## b + a twice
void W::probe() { f2(b + a, b + a); } void probe() {}
== this_sub_stmt ## b - a twice in two statements
void W::probe() { gx = b - a; gy = b - a; } void probe() {}
== p_sub ## p->right - p->left twice
void probe(R *p) { f2(p->right - p->left, p->right - p->left); }
== g_sub ## gr.right - gr.left twice
void probe() { f2(gr.right - gr.left, gr.right - gr.left); }
== v_sub ## r at offset 0
void V::probe() { f2(r.right - r.left, r.right - r.left); } void probe() {}
== this_mul ## b * a twice
void W::probe() { f2(b * a, b * a); } void probe() {}
== this_sub1 ## b - 1 twice
void W::probe() { f2(b - 1, b - 1); } void probe() {}
== this_sub_named ## named t = b - a, used twice
void W::probe() { int t = b - a; f2(t, t); } void probe() {}
== p_sub_this ## pointer copy of this
void W::probe() { W *p = this; f2(p->b - p->a, p->b - p->a); } void probe() {}
