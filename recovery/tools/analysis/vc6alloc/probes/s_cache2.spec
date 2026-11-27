extern int g, gx, gy, gz, garr[64]; extern char gc; extern short gs;
extern int *gp;
struct S { int a, b, c, d; char e; S *n; };
struct P { int a, b; char e; int k(); void probe(int); };
extern S gS, gT[100];
extern void f1(int); extern void f2(int, int); extern int fr(); extern void fp(int *);
== t_call ## this->a twice, member call between
void P::probe(int) { gx = a + 1; k(); gy = a + 2; }
== t_gstore ## this->a twice, global store between
void P::probe(int) { gx = a + 1; gy = a + 2; }
== t_selfstore ## this->a twice, this->b store between
void P::probe(int) { gz = a + 1; b = 3; gy = a + 2; }
== t_localstore ## this->a twice, only a local changes between
void P::probe(int v) { int t = v * 3; t += a; f1(t + a); }
== i_gstore ## gT[i].a twice, gx store between
void probe(int i) { gx = gT[i].a + 1; gy = gT[i].a + 2; }
== i_pstore ## gT[i].a twice, p->b store between
void probe(int i, S *p) { gx = gT[i].a + 1; p->b = 3; gy = gT[i].a + 2; }
== i_constidx ## gT[5].a twice, gx store between
void probe() { gx = gT[5].a + 1; gy = gT[5].a + 2; }
== p_noStore ## p->a used three times in one expression list
void probe(S *p) { f2(p->a + 1, p->a * p->a); }
== p_cmp_use ## if (p->a > 3) gx = p->a
void probe(S *p) { if (p->a > 3) gx = p->a; }
== p_cmp_use_g ## if (p->a > 3) { gy = 1; gx = p->a; }
void probe(S *p) { if (p->a > 3) { gy = 1; gx = p->a; } }
== gp_twice ## global pointer gp deref twice, store via it between
void probe() { gx = *gp + 1; *gp = 7; gy = gp[1]; }
== gptr_base ## global pointer as base: gS.n->a, store gS.n->b, gS.n->c
void probe() { gS.n->a = 1; gS.n->b = 2; gS.n->c = 3; }
== gptr_base_call ## gS.n->a, call, gS.n->b
void probe() { gS.n->a = 1; f1(0); gS.n->b = 2; }
// (d) CSE of pure expressions
== e_block ## a*b twice in one block
void probe(int a, int b) { gx = a * b; gy = a * b + 1; }
== e_join ## a*b, if-arm store, a*b after join
void probe(int a, int b, int c) { gx = a * b; if (c) gy = 1; gz = a * b; }
== e_call ## a*b, call, a*b
void probe(int a, int b) { f1(a * b); f1(a * b); }
== e_call3 ## a*b, call, a*b, call, a*b
void probe(int a, int b) { f1(a * b); f1(a * b); f1(a * b); }
== e_add_call ## a+b around a call
void probe(int a, int b) { f1(a + b); f1(a + b); }
== e_shift_call ## a<<3 around a call
void probe(int a) { f1(a << 3); f1(a << 3); }
== e_loop ## a*b in a loop with call: hoisted?
void probe(int a, int b, int n) { for (int i = 0; i < n; i++) f1(a * b); }
== e_loop_nocall ## a*b in a loop without call
void probe(int a, int b, int n) { for (int i = 0; i < n; i++) garr[i] = a * b; }
== e_sibling ## a*b in both arms
void probe(int a, int b, int c) { if (c) gx = a * b; else gy = a * b; }
== e_ifthen ## a*b before and in then-arm
void probe(int a, int b, int c) { gx = a * b; if (c) gy = a * b; }
== e_assign_kill ## a*b, a reassigned, a*b
void probe(int a, int b) { gx = a * b; a = gz; gy = a * b; }
== e_after_loop ## a*b before loop, again after loop
void probe(int a, int b, int n) { gx = a * b; for (int i = 0; i < n; i++) garr[i] = i; gy = a * b; }
== e_g_mul_call ## g*3 across call (memory operand, killed)
void probe() { f1(g * 3); f1(g * 3); }
