struct W { int vx, vy, rb, ra, ec, oc; int pad[10]; };
struct R { int l, t, r, b; };
extern int gi; extern void sink(int, int); extern void sink1(int);
== vy_dies_top_lives ## vy - b + top (`sub vy,b; add vy,top`): the dying operand heads the chain
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; sink(top, top - b + w->vy); return 1; }
== top_dies_vy_lives ## top - b + vy
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; int bot = top - b + w->vy; sink1(bot * w->vy); return 1; }
== both_die ## top - b + vy (source order)
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; sink1(top - b + w->vy); return 1; }
== both_live ## vy copied: `mov r,vy; sub r,b; add r,top`
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; int bot = top - b + w->vy; sink(top, bot * w->vy); return 1; }
== struct_copy_is_a_use ## a later struct copy keeps top live: vy - b + top (draw_map ours)
int probe(W *w, int b, int c) { R r; if (b == w->vy) return 0; r.t = w->rb * c; r.b = r.t - b + w->vy; r.l = c; r.r = c; *(R *)&w->pad[0] = r; return 1; }
== locals_both_live_later_def_first ## v defined after t: v - b + t
int probe(W *w, int b, int c) { int t = w->rb * c; int v = w->vy * 3; sink(t, t - b + v); sink1(v); return 0; }
== locals_both_live_later_def_first2 ## t defined after v: t - b + v
int probe(W *w, int b, int c) { int v = w->vy * 3; int t = w->rb * c; sink(t, v - b + t); sink1(v); return 0; }
== killed_cse ## global store kills vy: reload, top first
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; gi = c; sink(top, top - b + w->vy); return 1; }
== fresh_load_first ## no earlier vy: the fresh load heads the chain
int probe(W *w, int b, int c) { int top = w->rb * c; gi = top; sink1(top - b + w->vy); return 1; }
== single_use_folds ## a single-use top is substituted and refolded: rows + vy - 1, no sub
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb + w->ra + b - 1; sink1(top - b + w->vy); return 1; }
== spill_top ## top live across a hot loop, used once after
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; int bot = top - b + w->vy; int s0 = 0, s1 = 1, s2 = 2, s3 = 3, s4 = 4; for (int i = 0; i < bot; i++) { s0 += w->pad[i] * s1; s1 += s2 ^ i; s2 += s3 * i; s3 += s4 + i; s4 += s0 - i; } sink(s0 + s1 + s2 + s3 + s4, top); return 1; }
== spill_top_dead ## same, top not used after (control: top first)
int probe(W *w, int b, int c) { if (b == w->vy) return 0; int top = w->rb * c; int bot = top - b + w->vy; int s0 = 0, s1 = 1, s2 = 2, s3 = 3, s4 = 4; for (int i = 0; i < bot; i++) { s0 += w->pad[i] * s1; s1 += s2 ^ i; s2 += s3 * i; s3 += s4 + i; s4 += s0 - i; } sink(s0 + s1 + s2 + s3 + s4, 0); return 1; }
