extern int g, gx, gy, gz;
struct S { int a, b, c, d, e, f; };
extern S gT[100];
extern void f1(int); extern void f2(int, int);
== g2 ## gT[i] two fields, stores
void probe(int i) { gT[i].a = 1; gT[i].b = 2; }
== g2_call ## gT[i] two fields around a call
void probe(int i) { gT[i].a = 1; f1(0); gT[i].b = 2; }
== g3_call ## gT[i] three fields around calls
void probe(int i) { gT[i].a = 1; f1(0); gT[i].b = 2; f1(1); gT[i].c = 3; }
== g5_call ## five fields around calls
void probe(int i) { gT[i].a = 1; f1(0); gT[i].b = 2; f1(1); gT[i].c = 3; f1(2); gT[i].d = 4; f1(3); gT[i].e = 5; }
== p2 ## p[i] two fields
void probe(S *p, int i) { p[i].a = 1; p[i].b = 2; }
== p3 ## p[i] three fields
void probe(S *p, int i) { p[i].a = 1; p[i].b = 2; p[i].c = 3; }
== p2_call ## p[i] two fields around a call
void probe(S *p, int i) { p[i].a = 1; f1(0); p[i].b = 2; }
== p3_call ## p[i] three fields around calls
void probe(S *p, int i) { p[i].a = 1; f1(0); p[i].b = 2; f1(1); p[i].c = 3; }
== ptr3_call ## S *q = &gT[i] three fields around calls
void probe(int i) { S *q = &gT[i]; q->a = 1; f1(0); q->b = 2; f1(1); q->c = 3; }
== ptr2 ## S *q = &gT[i] two fields
void probe(int i) { S *q = &gT[i]; q->a = 1; q->b = 2; }
== loop_g ## loop over i with three fields
void probe(int n) { for (int i = 0; i < n; i++) { gT[i].a = 1; gT[i].b = 2; gT[i].c = 3; } }
== loop_g_call ## loop with call and three fields
void probe(int n) { for (int i = 0; i < n; i++) { gT[i].a = 1; f1(i); gT[i].b = 2; gT[i].c = 3; } }
== g4_reads_call ## reads of 4 fields around calls
void probe(int i) { f1(gT[i].a); f1(gT[i].b); f1(gT[i].c); f1(gT[i].d); }
