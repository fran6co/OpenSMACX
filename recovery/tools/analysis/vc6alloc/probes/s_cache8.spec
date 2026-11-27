extern int g, gx, gy, gz;
struct R { int left, top, right, bottom; };
struct T { int pad[3]; int w, h; };
struct W { int pad; T t; void probe(int); };
extern void fr(R *); extern void f2(int, int);
inline void offr(R *r, int dx, int dy) { r->left += dx; r->right += dx; r->top += dy; r->bottom += dy; }
== at_store ## this->t.h twice, store to an address-taken local RECT between
void W::probe(int k) { R r; r.top = t.h; r.bottom = k + t.h; fr(&r); } void probe() {}
== at_store_inl ## same, address only taken by an inline
void W::probe(int k) { R r; r.top = t.h; r.right = k; r.bottom = k + t.h; offr(&r, 1, 2); f2(r.top, r.bottom); } void probe() {}
== plain_local ## same with a plain (not address-taken) struct
void W::probe(int k) { R r; r.top = t.h; r.bottom = k + t.h; f2(r.top, r.bottom); } void probe() {}
== at_store_g ## global read twice, address-taken local store between
void W::probe(int k) { R r; r.top = g; r.bottom = k + g; fr(&r); } void probe() {}
