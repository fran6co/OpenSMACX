== st3_ifx
extern int gz0, gz1, gz2, gq[8];
void probe() { call(); gz0 = 0; gz1 = 0; gz2 = 0; call(); if (gq[1]) call(); if (gq[2]) call(); call(); gz0 = 0; }
== st3_eq0
extern int gz0, gz1, gz2, gq[8];
void probe() { call(); gz0 = 0; gz1 = 0; gz2 = 0; call(); if (gq[1] != 0) call(); if (gq[2] != 0) call(); call(); gz0 = 0; }
== st3_ret_ifx
extern int gz0, gz1, gz2;
void probe() { call(); gz0 = 0; gz1 = 0; gz2 = 0; call(); if (cond()) call(); if (cond()) call(); call(); gz0 = 0; }
== st3_ret_eq0
extern int gz0, gz1, gz2;
void probe() { call(); gz0 = 0; gz1 = 0; gz2 = 0; call(); if (cond() != 0) call(); if (cond() != 0) call(); call(); gz0 = 0; }
== st1_ifx
extern int gz0, gz1, gz2, gq[8];
void probe() { call(); gz0 = 0; call(); if (gq[1]) call(); if (gq[2]) call(); if (gq[3]) call(); call(); gz0 = 0; }
== st1_eq0
extern int gz0, gz1, gz2, gq[8];
void probe() { call(); gz0 = 0; call(); if (gq[1] != 0) call(); if (gq[2] != 0) call(); if (gq[3] != 0) call(); call(); gz0 = 0; }
== st1_loc_ifx
extern int gz0;
void probe() { call(); gz0 = 0; call(); int a = cond(); if (a) call(); int b = cond(); if (b) call(); int c = cond(); if (c) call(); call(); gz0 = 0; }
== st1_loc_eq0
extern int gz0;
void probe() { call(); gz0 = 0; call(); int a = cond(); if (a != 0) call(); int b = cond(); if (b != 0) call(); int c = cond(); if (c != 0) call(); call(); gz0 = 0; }
== s4_c0
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); call(); }
== s3_c0
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); call(); }
== s2s2
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; call(); gz[2] = 0; gz[3] = 0; call(); }
== s1x4
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; call(); gz[1] = 0; call(); gz[2] = 0; call(); gz[3] = 0; call(); }
== s1x3
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; call(); gz[1] = 0; call(); gz[2] = 0; call(); }
== s1x3_c1
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; call(); gz[1] = 0; call(); gz[2] = 0; call(); if (gq[0]) call(); }
== s1x2_c2
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; call(); gz[1] = 0; call(); if (gq[1]) call(); if (gq[0]) call(); }
== s1x2_p2
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; call(); gz[1] = 0; call(); use_a(0); use_a(0); }
== s3_c1
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); if (gq[0]) call(); }
== s3_p1
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); use_a(0); }
== s3_p2
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); use_a(0); use_a(0); }
== s3b_c2
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; if (gq[1]) call(); if (gq[0]) call(); }
== s3b_s1
extern int gz[16], gq[16];
void probe() { call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); gz[3] = 0; }
== b4_s1
extern char gb[16];
void probe() { call(); gb[0] = 0; gb[1] = 0; gb[2] = 0; gb[3] = 0; call(); gb[4] = 0; }
== loc4
extern int gq[16];
void probe() { int a=0,b=0,c=0,d=0; call(); use_a(a); use_b(b); call(); use_c(c); use_d(d); }
== loop_s2
extern int gz[16], gq[16];
void probe() { for (int k = 0; k < gq[0]; k++) { call(); gz[0] = 0; gz[1] = 0; } }
== loop_s1
extern int gz[16], gq[16];
void probe() { for (int k = 0; k < gq[0]; k++) { call(); gz[0] = 0; } }
== loop_s1c1
extern int gz[16], gq[16];
void probe() { for (int k = 0; k < gq[0]; k++) { call(); gz[0] = 0; if (gq[k]) call(); } }
== d2_s1
extern int gz[16], gq[16];
void probe() { for (int k = 0; k < gq[0]; k++) for (int j = 0; j < gq[1]; j++) { call(); gz[0] = 0; } }
== d1_s1_top2
extern int gz[16], gq[16];
void probe() { call(); gz[5] = 0; gz[6] = 0; for (int k = 0; k < gq[0]; k++) { call(); gz[0] = 0; } }
== d1_s1_top1
extern int gz[16], gq[16];
void probe() { call(); gz[5] = 0; for (int k = 0; k < gq[0]; k++) { call(); gz[0] = 0; } }
== d0_s2_arms
extern int gz[16], gq[16];
void probe() { call(); if (gq[0]) gz[0] = 0; else gz[1] = 0; call(); if (gq[1]) gz[2] = 0; else gz[3] = 0; call(); }
== d0_s4_ptr
struct T { int a, b, c, d; }; extern T *gt;
void probe() { T *t = gt; call(); t->a = 0; t->b = 0; call(); t->c = 0; t->d = 0; call(); }
== w_s4
extern short gw[16];
void probe() { call(); gw[0] = 0; gw[1] = 0; call(); gw[2] = 0; gw[3] = 0; call(); }
== loc_s4
extern int gq[16];
void probe() { int a, b; call(); a = 0; b = 0; use_a(a); call(); a = 0; b = 0; use_b(b); use_a(a); call(); }
== k1_s4
extern int gz[16];
void probe() { call(); gz[0] = 1; gz[1] = 1; call(); gz[2] = 1; gz[3] = 1; call(); }
== k1_s3
extern int gz[16];
void probe() { call(); gz[0] = 1; gz[1] = 1; call(); gz[2] = 1; call(); }
== km1_s4
extern int gz[16];
void probe() { call(); gz[0] = -1; gz[1] = -1; call(); gz[2] = -1; gz[3] = -1; call(); }
== k1_p6
extern int gz[16];
void probe() { call(); use_a(1); use_a(1); call(); use_a(1); use_a(1); call(); use_a(1); use_a(1); }
== k1_s2p4
extern int gz[16];
void probe() { call(); gz[0] = 1; gz[1] = 1; call(); use_a(1); use_a(1); use_a(1); use_a(1); call(); }
== ptr_s6
struct T { int a, b, c, d, e, f; }; extern T *gt;
void probe() { T *t = gt; call(); t->a = 0; t->b = 0; t->c = 0; call(); t->d = 0; t->e = 0; t->f = 0; call(); }
== ptr_s4_glob
struct T { int a, b, c, d; }; extern T *gt; extern int gz[8];
void probe() { T *t = gt; call(); t->a = 0; t->b = 0; call(); gz[0] = 0; gz[1] = 0; call(); }
== ptr_s4_noloc
struct T { int a, b, c, d; }; extern T *gt;
void probe() { call(); gt->a = 0; gt->b = 0; call(); gt->c = 0; gt->d = 0; call(); }
== this_s4
struct T { int a, b, c, d; void probe(); };
void T::probe() { call(); a = 0; b = 0; call(); c = 0; d = 0; call(); }
== this_s4_x
struct T { int a, b, c, d; void probe(); };
void T::probe() { call(); a = 0; b = 0; call(); c = 0; d = 0; call(); use_a(a); }
== idx_s4
extern int gz[64];
void probe(int i) { call(); gz[i] = 0; gz[i+1] = 0; call(); gz[i+2] = 0; gz[i+3] = 0; call(); }
== slot_s4
void probe() { int x[4]; call(); x[0] = 0; x[1] = 0; call(); x[2] = 0; x[3] = 0; use_a(x[0]+x[1]+x[2]+x[3]); call(); }
== p0_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call();  call();  call(); }
== p0_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call();  call(); gz[0] = 0; call(); }
== p0_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); gz[0] = 0; call(); gz[1] = 0; call(); }
== p0_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); gz[0] = 0; call(); gz[1] = 0; gz[2] = 0; call(); }
== p0_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); gz[0] = 0; gz[1] = 0; call(); gz[2] = 0; gz[3] = 0; call(); }
== p1_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call();  call(); t->a[0] = 0; call(); }
== p1_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; call(); gz[0] = 0; call(); }
== p1_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; call(); gz[0] = 0; gz[1] = 0; call(); }
== p1_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; gz[0] = 0; call(); gz[1] = 0; gz[2] = 0; call(); }
== p1_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; gz[0] = 0; call(); gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== p2_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; call(); t->a[1] = 0; call(); }
== p2_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; call(); t->a[1] = 0; gz[0] = 0; call(); }
== p2_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); gz[0] = 0; gz[1] = 0; call(); }
== p2_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); }
== p2_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; gz[0] = 0; call(); gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== p3_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; call(); t->a[1] = 0; t->a[2] = 0; call(); }
== p3_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); t->a[2] = 0; gz[0] = 0; call(); }
== p3_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); t->a[2] = 0; gz[0] = 0; gz[1] = 0; call(); }
== p3_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); }
== p3_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== p4_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); t->a[2] = 0; t->a[3] = 0; call(); }
== p4_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); t->a[2] = 0; t->a[3] = 0; gz[0] = 0; call(); }
== p4_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; gz[0] = 0; gz[1] = 0; call(); }
== p4_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); }
== p4_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); gz[0] = 0; gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== p5_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; call(); t->a[2] = 0; t->a[3] = 0; t->a[4] = 0; call(); }
== p5_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; t->a[4] = 0; gz[0] = 0; call(); }
== p5_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; t->a[4] = 0; gz[0] = 0; gz[1] = 0; call(); }
== p5_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); t->a[4] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); }
== p5_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); t->a[4] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== p6_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; t->a[4] = 0; t->a[5] = 0; call(); }
== p6_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; t->a[4] = 0; t->a[5] = 0; gz[0] = 0; call(); }
== p6_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); t->a[4] = 0; t->a[5] = 0; gz[0] = 0; gz[1] = 0; call(); }
== p6_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); t->a[4] = 0; t->a[5] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); }
== p6_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; t->a[4] = 0; call(); t->a[5] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== p7_g0
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; call(); t->a[3] = 0; t->a[4] = 0; t->a[5] = 0; t->a[6] = 0; call(); }
== p7_g1
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); t->a[4] = 0; t->a[5] = 0; t->a[6] = 0; gz[0] = 0; call(); }
== p7_g2
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; call(); t->a[4] = 0; t->a[5] = 0; t->a[6] = 0; gz[0] = 0; gz[1] = 0; call(); }
== p7_g3
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; t->a[4] = 0; call(); t->a[5] = 0; t->a[6] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; call(); }
== p7_g4
struct T { int a[16]; }; extern T *gt; extern int gz[16];
void probe() { T *t = gt; call(); t->a[0] = 0; t->a[1] = 0; t->a[2] = 0; t->a[3] = 0; t->a[4] = 0; call(); t->a[5] = 0; t->a[6] = 0; gz[0] = 0; gz[1] = 0; gz[2] = 0; gz[3] = 0; call(); }
== this2
struct S { int a[16]; void probe(); };
void S::probe() { call(); a[0] = 0; call(); a[1] = 0; call(); }
== this3
struct S { int a[16]; void probe(); };
void S::probe() { call(); a[0] = 0; call(); a[1] = 0; a[2] = 0; call(); }
== this4
struct S { int a[16]; void probe(); };
void S::probe() { call(); a[0] = 0; a[1] = 0; call(); a[2] = 0; a[3] = 0; call(); }
== this5
struct S { int a[16]; void probe(); };
void S::probe() { call(); a[0] = 0; a[1] = 0; call(); a[2] = 0; a[3] = 0; a[4] = 0; call(); }
== this6
struct S { int a[16]; void probe(); };
void S::probe() { call(); a[0] = 0; a[1] = 0; a[2] = 0; call(); a[3] = 0; a[4] = 0; a[5] = 0; call(); }
== this7
struct S { int a[16]; void probe(); };
void S::probe() { call(); a[0] = 0; a[1] = 0; a[2] = 0; call(); a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; call(); }
