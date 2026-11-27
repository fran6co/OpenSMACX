extern int g, gx, gy, gz;
struct R { int left, top, right, bottom; };
struct W { int pad; R r; int mw() { return r.right - r.left; } void probe(); };
inline int rw(R *r) { return r->right - r->left; }
inline int rl(R *r) { return r->left; }
inline int rr(R *r) { return r->right; }
extern R gr;
extern void f2(int, int); extern void f3(int, int, int);
== rl_twice ## identity inline twice
void W::probe() { f2(rl(&r), rl(&r)); } void probe() {}
== rw_rl ## rw and rl
void W::probe() { f2(rw(&r), rl(&r)); } void probe() {}
== rl_rw ## rl first then rw (arguments right-to-left)
void W::probe() { f2(rl(&r), rw(&r)); } void probe() {}
== rw_direct ## rw and the written-out width
void W::probe() { f2(rw(&r), r.right - r.left); } void probe() {}
== direct_rw ## written-out first
void W::probe() { f2(r.right - r.left, rw(&r)); } void probe() {}
== mw_twice ## member inline twice
void W::probe() { f2(mw(), mw()); } void probe() {}
== rw_twice_glob ## rw(&gr) twice
void probe() { f2(rw(&gr), rw(&gr)); }
== rw_twice_ptr ## rw(p) twice
void probe(R *p) { f2(rw(p), rw(p)); }
== rw_twice_stmt ## rw in two statements, no kill
void W::probe() { int a = rw(&r); int b = rw(&r); f2(a, b); } void probe() {}
== rw_plus ## rw(&r) + rw(&r) one expression
void W::probe() { gx = rw(&r) + rw(&r); } void probe() {}
== rr_twice ## rr twice
void W::probe() { f2(rr(&r) + 1, rr(&r) + 2); } void probe() {}
