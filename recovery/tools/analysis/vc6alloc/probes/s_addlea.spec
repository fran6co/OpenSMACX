struct PD { int r; int pad[50]; int d[8]; int z[100]; };
struct BS { short x, y; char fc; char pad[3]; int pop; int pad2[20]; };
extern PD P[8]; extern BS B[]; extern int gt, gx; extern int g(int); extern int k(int);
inline int h(int f, int w, int t) { return P[f].d[w] & t; }
== inline_field ## expect lea (field read inline)
int probe(int f, int t) { int s = 0; if (h(f, t, 2)) s = 1; for (int i = 0; i < gx; i++) { int b = g(i); if (b >= 0) { if (B[b].fc == f || h(f, B[b].fc, 7)) { s = -9; break; } s += P[B[b].fc].r * B[b].pop; if (k(b)) s += 3; } } return s; }
== named_local ## expect add into reloaded
int probe(int f, int t) { int s = 0; if (h(f, t, 2)) s = 1; for (int i = 0; i < gx; i++) { int b = g(i); if (b >= 0) { int w = B[b].fc; if (w == f || h(f, w, 7)) { s = -9; break; } s += P[B[b].fc].r * B[b].pop; if (k(b)) s += 3; } } return s; }
