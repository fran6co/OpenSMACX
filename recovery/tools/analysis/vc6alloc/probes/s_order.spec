extern volatile int va, vb, vc, vd; extern int gc, gd, ge, gx, gy, gz;
extern void f1(int);
== t_then_v ## twopass: v eax, t ecx; onepass: t eax, v ecx
void probe() { int t = va; int v = vb; gc = v; gd = v; gx = t; }
== v_then_t ## both: v eax, t ecx
void probe() { int v = vb; int t = va; gc = v; gd = v; gx = t; }
== t_then_z ## zero-tested v
void probe() { int t = va; int v = vb; if (v) gc = 1; gx = t; }
== t2_then_v
void probe() { int t = va; int u = vc; int v = vb; gc = v; gd = v; gx = t; gy = u; }
== c_t_then_v ## cursor after one value at eax
void probe() { gz = va + 1; int t = va; int v = vb; gc = v; gd = v; gx = t; }
