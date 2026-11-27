extern volatile int va, vb, vc, vd; extern int gc, gd, ge, gx, gy, gz;
extern void f1(int);
== zt_primed ## p1: eax ; cursor: ecx
void probe() { gz = va + 1; if (vb) gc = 1; }
== zt_primed2 ## p1: eax; cursor: edx
void probe() { gz = va + 1; gy = vc + 1; if (vb) gc = 1; }
== zt_ret_primed
int probe() { gz = va + 1; if (vb) return 1; return 2; }
== cmp_primed
void probe() { gz = va + 1; if (vb > vc) gc = 1; }
== xblock_primed ## t crosses the branch: p1 eax ; cursor ecx
void probe() { gz = va + 1; int t = vc; if (gd) gc = 1; gx = t; }
== xblock_primed_z
void probe() { gz = va + 1; int t = vc; if (vb) gc = 1; gx = t; }
== local_primed ## single-use local in block: cursor ecx
void probe() { gz = va + 1; gx = vc; }
== cmpk_primed
void probe() { gz = va + 1; if (vb > 5) gc = 1; }
== zt_used_after
void probe() { gz = va + 1; int t = vb; if (t) gc = 1; }
