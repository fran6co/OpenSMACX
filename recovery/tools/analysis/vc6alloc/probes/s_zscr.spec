extern int g, gx, gy, gz, gw, gv; extern int garr[64];
struct S { int a, b, c, d; };
extern void f1(int);
== z2 ## two zero stores, call-free
void probe() { gx = 0; gy = 0; }
== z3
void probe() { gx = 0; gy = 0; gz = 0; }
== z4
void probe() { gx = 0; gy = 0; gz = 0; gw = 0; }
== z2p ## two zero stores via pointer
void probe(S *p) { p->a = 0; p->b = 0; }
== z3p
void probe(S *p) { p->a = 0; p->b = 0; p->c = 0; }
== z1_cmp ## one store + compare against 0 of a reg value
void probe(int c) { if (c) gx = 0; gy = 0; }
== z_arms ## zero store in both arms
void probe(int c) { if (c) gx = 0; else gy = 0; }
== z_loop1 ## one zero store in a call-free loop
void probe(int n) { for (int i = 0; i < n; i++) garr[i * 2] = 0; }
== z_loop2 ## two zero stores in a call-free loop
void probe(S *p, int n) { for (int i = 0; i < n; i++) { p[i].a = 0; p[i].c = 0; } }
== k3 ## three stores of 5, call-free
void probe() { gx = 5; gy = 5; gz = 5; }
== k_loop ## stores 5 and 7 in a loop
void probe(S *p, int n) { for (int i = 0; i < n; i++) { p[i].a = 5; p[i].c = 7; p[i].d = 7; } }
== z_push2 ## two pushes of 0, call-free between
void probe() { gx = 0; f1(0); }
