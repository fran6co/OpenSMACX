extern int va, vb; extern void f0(); extern void f1(int); extern void f2(int, int); extern int g, g2;
== xj_ref
int probe(int a, int b, int c) { int v = va; if (a) { f1(1); } else { f1(2); } f1(v); f1(v); return 0; }
== xj
int probe(int a, int b, int c) { int v = va; if (a) { f1(1); f1(v); } else { f1(2); f1(v); } f1(v); return 0; }
== hoist_ref
int probe(int a, int b, int c) { int v = va; f1(v); if (a) { f1(1); } else { f1(2); } f1(v); return 0; }
== hoist
int probe(int a, int b, int c) { int v = va; if (a) { f1(v); f1(1); } else { f1(v); f1(2); } f1(v); return 0; }
== thr_ref
int probe(int a, int b, int c) { int v = va; if (v) { f1(1); } f1(v); return 0; }
== thr_else
int probe(int a, int b, int c) { int v = va; if (v) { f1(1); } else if (v) { f1(v); } f1(v); return 0; }
== thr_seq
int probe(int a, int b, int c) { int v = va; if (!v) goto L; f1(1); if (v) f1(2); L: f1(v); return 0; }
== thr_and
int probe(int a, int b, int c) { int v = va; if (v && a) { f1(1); } else if (v && b) { f1(2); } f1(v); return 0; }
== thr_ne
int probe(int a, int b, int c) { int v = va; if (v == 3) { f1(1); } else if (v == 3) { f1(v); } f1(v); return 0; }
== thr_two
int probe(int a, int b, int c) { int v = va; if (v) { f1(1); if (v) f1(2); } f1(v); return 0; }
== cp_ref
int probe(int a, int b, int c) { int v = va; int t; if (a) t = 5; else t = 7; f1(t); f1(v); return 0; }
== cp
int probe(int a, int b, int c) { int v = va; int t; if (a) t = v; else t = 7; f1(t); f1(v); return 0; }
== full_id
int probe(int a, int b, int c) { int v = va; if (a) { f1(1); f1(v); } else { f1(1); f1(v); } f1(v); return 0; }
== full_call
int probe(int a, int b, int c) { int v = va; if (a) { f1(v); } else { f1(v); } f1(v); return 0; }
== full_v
int probe(int a, int b, int c) { int v = va; if (v) { f1(1); f1(v); } else { f1(1); f1(v); } f1(v); return 0; }
== full_b
int probe(int a, int b, int c) { int v = va; if (b) { f2(v, 1); } else { f2(v, 1); } f1(v); return 0; }
== hoist2
int probe(int a, int b, int c) { int v = va; if (a) { f1(v); f1(v); f1(1); } else { f1(v); f1(v); f1(2); } f1(v); return 0; }
== hoist_g
int probe(int a, int b, int c) { int v = va; if (a) { g = v; f1(1); } else { g = v; f1(2); } f1(v); return 0; }
== ss
int probe(int a, int b, int c) { int v = va; if (a) { g = v; } else { g = v; } f1(v); return 0; }
