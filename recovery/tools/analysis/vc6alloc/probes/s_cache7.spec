extern int g, gx, gy, gz;
struct R { int left, top, right, bottom; };
struct W { int pad; R r; int a, b; R r2; void probe(); };
extern void f2(int, int); extern void f3(int, int, int);
== n_sub_direct ## r.right - a twice
void W::probe() { f2(r.right - a, r.right - a); } void probe() {}
== n_add ## r.right + r.left twice
void W::probe() { f2(r.right + r.left, r.right + r.left); } void probe() {}
== n_mul ## r.right * r.left twice
void W::probe() { f2(r.right * r.left, r.right * r.left); } void probe() {}
== n_sub ## r.right - r.left twice
void W::probe() { f2(r.right - r.left, r.right - r.left); } void probe() {}
== n_sub_r2 ## r2.right - r2.left twice (offset 32)
void W::probe() { f2(r2.right - r2.left, r2.right - r2.left); } void probe() {}
== n_leaf_plus1 ## r.right + 1 twice
void W::probe() { f2(r.right + 1, r.right + 1); } void probe() {}
== n_leaf_twoleaves ## r.right and r.left separately twice
void W::probe() { f3(r.right, r.left, r.right + r.left); } void probe() {}
== d_sub_offset ## b - a where b, a after padding; control
void W::probe() { f2(b - pad, b - pad); } void probe() {}
== n_sub_ptr ## R *q = &r; q->right - q->left twice
void W::probe() { R *q = &r; f2(q->right - q->left, q->right - q->left); } void probe() {}
