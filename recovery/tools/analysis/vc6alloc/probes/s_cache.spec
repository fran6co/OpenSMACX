extern int g, gx, gy, gz, garr[64]; extern char gc; extern short gs;
extern int *gp;
struct S { int a, b, c, d; char e; S *n; void m(); int k(); };
extern S gS, gT[100];
extern void f1(int); extern void f2(int, int); extern int fr(); extern void fp(int *);
// (a) cached loads: is the second read of g CSE'd?
== a_nokill ## two reads, no store between: one load
void probe() { f2(g + 1, g + 2); }
== a_call ## call between: reload
void probe() { f1(g); f1(g); }
== a_storeother ## store to another global between
void probe() { gx = g + 1; gy = g + 2; }
== a_storechar ## store to a char global between
void probe() { gx = g + 1; gc = 3; gy = g + 2; }
== a_storeptr ## store through a pointer param between
void probe(int *p) { gx = g + 1; *p = 3; gy = g + 2; }
== a_storegp ## store through a global pointer between
void probe() { gx = g + 1; *gp = 3; gy = g + 2; }
== a_storearr ## store to garr[i] between
void probe(int i) { gx = g + 1; garr[i] = 3; gy = g + 2; }
== a_fld_storefld ## p->a twice, p->b stored between
void probe(S *p) { gx = p->a + 1; p->b = 3; gy = p->a + 2; }
== a_fld_storeq ## p->a twice, q->b stored between
void probe(S *p, S *q) { gx = p->a + 1; q->b = 3; gy = p->a + 2; }
== a_fld_storeg ## p->a twice, global store between (gx = is itself a store)
void probe(S *p) { gx = p->a + 1; gy = p->a + 2; }
== a_fld_storechar ## p->a twice, p->e (char) stored between
void probe(S *p) { gx = p->a + 1; p->e = 3; gy = p->a + 2; }
== a_glob_struct ## gS.a twice, gS.b stored between
void probe() { gx = gS.a + 1; gS.b = 3; gy = gS.a + 2; }
== a_glob_struct_p ## gS.a twice, *p stored between
void probe(int *p) { gx = gS.a + 1; *p = 3; gy = gS.a + 2; }
== a_arr_idx ## gT[i].a twice, gT[j].b stored between
void probe(int i, int j) { gx = gT[i].a + 1; gT[j].b = 3; gy = gT[i].a + 2; }
== a_arr_idx_same ## gT[i].a twice, gT[j].a stored between
void probe(int i, int j) { gx = gT[i].a + 1; gT[j].a = 3; gy = gT[i].a + 2; }
== a_if_join ## read before, store in arm, read after join
void probe(int c) { gx = g + 1; if (c) gy = 5; gz = g + 2; }
== a_if_arm_call ## call in one arm, read after join
void probe(int c) { gx = g + 1; if (c) f1(5); gz = g + 2; }
== a_if_then ## read before, read inside then-arm (single pred)
void probe(int c) { gx = g + 1; if (c) gz = g + 2; }
== a_if_both ## read in both arms only, nothing before
void probe(int c) { if (c) gx = g + 1; else gy = g + 2; gz = 0; }
== a_loop_inv ## loop-invariant read of g, loop stores to garr[i]
void probe() { for (int i = 0; i < 64; i++) garr[i] = g; }
== a_loop_inv2 ## loop-invariant read of g, loop stores to gx
void probe(int n) { for (int i = 0; i < n; i++) gx += g; }
== a_loop_inv_call ## loop with a call
void probe(int n) { for (int i = 0; i < n; i++) f1(g); }
== a_loop_fld ## loop-invariant p->a, stores to p->b
void probe(S *p, int n) { for (int i = 0; i < n; i++) p->b += p->a; }
== a_three ## three reads in three statements, stores between
void probe() { gx = g; gy = g; gz = g; }
== a_short ## short global, char store between
void probe() { gx = gs + 1; gc = 1; gy = gs + 2; }
== a_cmp_then_use ## if (g) use g
void probe() { if (g > 3) f1(g); }
== a_cmp_then_use2 ## if (g) gx = g
void probe() { if (g > 3) gx = g; }
== a_named_call ## named local across a call vs reread
void probe() { int t = g; f1(t); f1(t); }
== a_addr_taken ## address-taken local read twice around a store via pointer
void probe(int *p) { int v = fr(); fp(&v); gx = v + 1; *p = 2; gy = v + 2; }
