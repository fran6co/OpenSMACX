extern int g, gx, gy, gz; 
struct R { int left, top, right, bottom; };
struct W { int pad; R r; void probe(); void probe2(); };
inline int rw(R *r) { return r->right - r->left; }
inline int rl(R *r) { return r->left; }
extern void f2(int, int); extern void f3(int, int, int);
== inl_vs_direct_arg ## r.left direct and inside inline rw in another argument
void W::probe() { f2(r.left, rw(&r)); } void probe() {}
== written_out_arg ## the same written out
void W::probe() { f2(r.left, r.right - r.left); } void probe() {}
== inl_twice_arg ## rw twice in two arguments
void W::probe() { f2(rw(&r), rw(&r)); } void probe() {}
== inl_stmt ## direct then inline in the next statement
void W::probe() { gx = r.left; gy = rw(&r); } void probe() {}
== inl_stmt_noKill ## direct then inline, no store between (one call)
void W::probe() { f2(r.left + 1, rw(&r) + 2); } void probe() {}
== inl_identity ## inline that only reads left, and a direct read
void W::probe() { f2(r.left, rl(&r)); } void probe() {}
== glob_inl ## global rect: direct and inline
extern R gr; void probe() { f2(gr.left, rw(&gr)); }
== glob_written ## global rect written out
extern R gr; void probe() { f2(gr.left, gr.right - gr.left); }
== param_inl ## pointer param: direct and inline
void probe(R *p) { f2(p->left, rw(p)); }
== param_written
void probe(R *p) { f2(p->left, p->right - p->left); }
== inl_local_inl ## inline result named then used twice
void W::probe() { int w = rw(&r); f3(w, r.left, r.right); } void probe() {}
== sub_fold ## sum with the field twice, folded operand
void W::probe() { gx = r.bottom - r.left - r.top + r.right - r.left; } void probe() {}
