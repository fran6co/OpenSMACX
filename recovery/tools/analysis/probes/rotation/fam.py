"""Variant families for run.py: name -> ([(key, X, extra_decls)], defs)."""
F = {}

# A. what one statement before the probe counts for
F['A_basic'] = [
    ('none', '', ''),
    ('load1', 'f1(gd + 1);', ''),
    ('load2', 'f1(gd + 1); f1(ge + 1);', ''),
    ('ldplain', 'f1(gd);', ''),
    ('store', 'gd = ge;', ''),
    ('imm', 'gd = 5;', ''),
    ('push', 'f2(5, 6);', ''),
    ('callres', 'f1(g0());', ''),
    ('callres1', 'f1(g0() + 1);', ''),
    ('callst', 'gd = g0();', ''),
    ('param', 'f1(p);', ''),
    ('param1', 'f1(p + 1);', ''),
    ('addmem', 'gd += ge;', ''),
    ('addimm', 'gd += 5;', ''),
    ('inc', '++gd;', ''),
    ('idx', 'f1(garr[gd]);', ''),
    ('idxp', 'f1(garr[p]);', ''),
    ('idxk', 'f1(garr[3]);', ''),
    ('field', 'f1(gps->b);', ''),
    ('field2', 'f1(gps->b + gps->c);', ''),
    ('sfield', 'f1(s->b);', ''),
    ('deref', 'f1(*pp);', ''),
    ('lea', 'f1((int)&gsa[p]);', ''),
    ('leafld', 'f1((int)&s->c);', ''),
    ('byte', 'f1(guc);', ''),
    ('sbyte', 'f1(gsc);', ''),
    ('short', 'f1(gsh);', ''),
    ('cmpmem0', 'if (gd) f0();', ''),
    ('cmpmem', 'if (gd > ge) f0();', ''),
    ('cmpk', 'if (gd > 5) f0();', ''),
    ('cmpp', 'if (p > q) f0();', ''),
]

# B. dead, CSE'd and folded values
F['B_dead'] = [
    ('none', '', ''),
    ('deadlocal', 'int u = gd + 1; (void)u;', ''),
    ('deadcall', 'g1(gd + 1);', ''),
    ('deadexpr', 'gd + 1;', ''),
    ('cse2p', 'f1(p + q); f1(p + q);', ''),
    ('cse1p', 'f1(p + q);', ''),
    ('csest', 'gd = p + q; ge = p + q;', ''),
    ('csest1', 'gd = p + q;', ''),
    ('twouse', 'gd = ge; gf = ge;', ''),
    ('oneuse', 'gd = ge;', ''),
    ('deadst', 'gd = ge + 1; gd = 0;', ''),
    ('deadst2', 'gd = g0(); gd = 0;', ''),
    ('foldk', 'f1(p * 0);', ''),
    ('foldk2', 'f1(p - p);', ''),
    ('fold3', 'f1(3 + 4);', ''),
    ('ifk', 'if (0) f1(gd + 1);', ''),
    ('ifkt', 'if (1) f1(gd + 1);', ''),
]

# C. blocks and joins
F['C_join'] = [
    ('none', '', ''),
    ('then1', 'if (p) f1(gd + 1);', ''),
    ('then2', 'if (p) { f1(gd + 1); f1(ge + 1); }', ''),
    ('else1', 'if (p) f0(); else f1(gd + 1);', ''),
    ('both1', 'if (p) f1(gd + 1); else f1(ge + 1);', ''),
    ('t1e2', 'if (p) f1(gd + 1); else { f1(ge + 1); f1(gf + 1); }', ''),
    ('t2e1', 'if (p) { f1(gd + 1); f1(ge + 1); } else f1(gf + 1);', ''),
    ('t2e0', 'if (p) { f1(gd + 1); f1(ge + 1); } else f0();', ''),
    ('label', 'f1(gd + 1); lab: f0(); if (q) goto lab;', ''),
    ('loop', 'for (int i = 0; i < p; ++i) f1(gd + 1);', ''),
    ('loopi', 'for (int i = 0; i < p; ++i) f1(garr[i]);', ''),
    ('while', 'while (g0()) f1(gd + 1);', ''),
    ('ret', 'if (p) { f1(gd + 1); return; }', ''),
    ('ret2', 'if (p) { f1(gd + 1); f1(ge + 1); return; }', ''),
    ('ret0', 'if (p) return;', ''),
    ('pre_ret', 'f1(gf + 1); if (p) { f1(gd + 1); return; }', ''),
    ('pre_ret2', 'f1(gf + 1); if (p) { f1(gd + 1); f1(ge + 1); return; }', ''),
    ('thenret', 'if (p) { f1(gd + 1); return; } f1(ge + 1);', ''),
]

# D. inline expansions
F['D_inline'] = [
    ('none', '', ''),
    ('add1', 'f1(add1(gd));', ''),
    ('plain1', 'f1(gd + 1);', ''),
    ('idn', 'f1(idn(gd));', ''),
    ('nva', 'f1(nva(gd));', ''),
    ('cat', 'cat_to(gp, gs.t);', ''),
    ('catw', '*gp = 0; strcat(gp, gs.t);', ''),
    ('twice', 'f1(twice(gd));', ''),
    ('m0', 'gs.m0();', ''),
    ('m1', 'gps->m1(gd + 1);', ''),
]

# E. fixed-register values
F['E_fixed'] = [
    ('none', '', ''),
    ('shl', 'f1(gd << ge);', ''),
    ('shlk', 'f1(gd << 3);', ''),
    ('div', 'f1(gd / ge);', ''),
    ('mod', 'f1(gd % ge);', ''),
    ('divk', 'f1(gd / 3);', ''),
    ('mul', 'f1(gd * ge);', ''),
    ('mulk', 'f1(gd * 2099);', ''),
    ('mulk3', 'f1(gd * 3);', ''),
    ('mulk5', 'f1(gd * 5);', ''),
    ('mulk9', 'f1(gd * 9);', ''),
    ('retv', 'gd = g1(ge + 1);', ''),
    ('strlen', 'f1(strlen(gp) + 1);', ''),
    ('neg', 'f1(-gd);', ''),
    ('not', 'f1(!gd);', ''),
    ('cond', 'f1(gd ? ge : gf);', ''),
    ('bool', 'f1(gd > ge);', ''),
]

# F. byte vs dword
F['F_width'] = [
    ('none', '', ''),
    ('dw', 'gd = ge + 1;', ''),
    ('bytest', 'guc = (unsigned char)(ge + 1);', ''),
    ('byteld', 'gd = guc + 1;', ''),
    ('bytecp', 'gs.u = guc;', ''),
    ('wordcp', 'gs.w = gsh;', ''),
    ('dwcp', 'gs.a = gd;', ''),
    ('ptrst', '*gp = 0;', ''),
    ('ptrst2', '*gp = (char)gd;', ''),
]


# G. tail merging, cross jumping, duplicated loop tests
F['G_merge'] = [
    ('none', '', ''),
    ('tail_same', 'if (p) { f0(); f1(gd + 1); } else { f2(1, 2); f1(gd + 1); }', ''),
    ('tail_one', 'if (p) { f0(); } else { f2(1, 2); } f1(gd + 1);', ''),
    ('ret_same', 'if (p) { f0(); f1(gd + 1); return; } f2(1, 2); f1(gd + 1); return;', ''),
    ('while_g', 'while (gd > 3) f0();', ''),
    ('while_gg', 'while (gd > ge) f0();', ''),
    ('for_g', 'for (int i = 0; i < gd; ++i) f0();', ''),
    ('for_gk', 'for (int i = 0; i < gd + 1; ++i) f0();', ''),
    ('do_g', 'do f0(); while (gd > ge);', ''),
    ('and2', 'if (gd > ge && gf > ge) f0();', ''),
    ('or2', 'if (gd > ge || gf > ge) f0();', ''),
    ('sw', 'switch (gd) { case 1: f1(ge + 1); break; case 2: f1(gf + 1); break; }', ''),
    ('sw0', 'switch (gd) { case 1: f0(); break; case 2: f2(1, 2); break; }', ''),
    ('ternst', 'gd = p ? ge : gf;', ''),
]

# H. returns and return values before the probe (the probe sits in the else arm / after)
F['H_ret'] = [
    ('none', 'MARK return 0;', ''),
    ('retk', 'if (p) return 5; MARK return 0;', ''),
    ('retp', 'if (p) return q; MARK return 0;', ''),
    ('retg', 'if (p) return gd; MARK return 0;', ''),
    ('retg1', 'if (p) return gd + 1; MARK return 0;', ''),
    ('retfld', 'if (p) return gps->b; MARK return 0;', ''),
    ('ret_else', 'if (p) { f0(); return gd; } else { MARK } return 0;', ''),
    ('then_ld', 'if (p) { f1(gd + 1); return 1; } else { MARK } return 0;', ''),
    ('then_ldr', 'if (p) { f1(gd + 1); return gd; } else { MARK } return 0;', ''),
    ('then_ldp', 'if (p) { f1(gd + 1); return q; } else { MARK } return 0;', ''),
    ('mul2099', 'if (p) { return garr[q * 2099]; } MARK return 0;', ''),
    ('mul2099b', 'if (p) { return garr[q * 2099] + garr[q * 2099 + 1]; } MARK return 0;', ''),
    ('mul2099c', 'if (p) { if (garr[q * 2099 + 5] == 0 || garr[q * 2099 + garr[q * 2099 + 9]] & 4) return 3; } MARK return 0;', ''),
]

# I. folded compares and tests (peephole after allocation?)
F['I_fold'] = [
    ('none', '', ''),
    ('ucmpk', 'if (guc == 3) f0();', ''),
    ('ucmpk_nx', 'if (guc == 3) gd = 1;', ''),
    ('dcmpk', 'if (gd == 3) f0();', ''),
    ('dtest', 'if ((gd & 4) != 0) f0();', ''),
    ('ftest', 'if ((gps->b & 4) != 0) f0();', ''),
    ('atest', 'if ((garr[p] & 4) != 0) f0();', ''),
    ('ptest', 'if ((p & 4) != 0) f0();', ''),
    ('btest', 'if ((guc & 4) != 0) f0();', ''),
    ('scmp', 'if (gsh == 3) f0();', ''),
    ('fcmpk', 'if (gps->b == 3) f0();', ''),
    ('pcmpk', 'if (p == 3) f0();', ''),
    ('pcmpq', 'if (p == q) f0();', ''),
    ('dcmpp', 'if (gd == p) f0();', ''),
    ('ucmpu', 'if (guc == gs.u) f0();', ''),
]

# J. compare operand order: which side takes the cursor
F['J_cmp'] = [
    ('none', '', ''),
    ('gt', 'if (gd > ge) f0();', ''),
    ('lt_sw', 'if (ge < gd) f0();', ''),
    ('eq', 'if (gd == ge) f0();', ''),
    ('eq_sw', 'if (ge == gd) f0();', ''),
    ('ne', 'if (gd != ge) f0();', ''),
    ('ge1', 'if (gd + 1 >= ge) f0();', ''),
    ('ge1_sw', 'if (ge <= gd + 1) f0();', ''),
    ('fld', 'if (gps->b > ge) f0();', ''),
    ('fld_sw', 'if (ge < gps->b) f0();', ''),
    ('pre_gt', 'f1(gf); if (gd > ge) f0();', ''),
    ('pre_lt', 'f1(gf); if (ge < gd) f0();', ''),
    ('ldcmp', 'int nb = *pp + 1; if (nb >= gd) nb = gd; *pp = nb;', ''),
    ('ldcmp_sw', 'int nb = *pp + 1; if (gd <= nb) nb = gd; *pp = nb;', ''),
    ('ldcmp_min', 'int nb = *pp + 1; *pp = nb < gd ? nb : gd;', ''),
]

# K. two-pass check: a multi-use / named value defined after single-use temps
F['K_twopass'] = [
    ('none', '', ''),
    ('tmp2', 'gs.a = gd + 1; gs.b = ge + 1;', ''),
    ('tmp2_mu', 'gs.a = gd + 1; gs.b = ge + 1; gs.c = gf; gs.d = gf;', ''),
    ('mu_first', 'gs.c = gf; gs.d = gf; gs.a = gd + 1; gs.b = ge + 1;', ''),
    ('mu_span', 'int v = gf; gs.a = gd + 1; gs.b = ge + 1; gs.c = v; gs.d = v;', ''),
    ('ptr_mu', 'gs.a = gd + 1; *pp = 1; pp[1] = 2;', ''),
    ('ptr_mu2', 'gs.a = gd + 1; gs.b = ge + 1; *pp = 1; pp[1] = 2;', ''),
    ('zt', 'gs.a = gd + 1; if (gf) gs.b = ge + 1;', ''),
    ('zt2', 'gs.a = gd + 1; gs.b = ge + 1; if (gf) gs.c = 2;', ''),
]

# L. tail merging after allocation: duplicated statements cross-jumped into one copy still advance
F['L_xjump'] = [
    ('none', '', ''),
    ('dup', 'if (p) { f0(); f1(gd + 1); } else { f1(ge + 1); f1(gf + 1); f1(gd + 1); }', ''),
    ('shared', 'if (p) { f0(); } else { f1(ge + 1); f1(gf + 1); } f1(gd + 1);', ''),
    ('dupret', 'if (p) { f0(); f1(gd + 1); return; } f1(ge + 1); f1(gf + 1); f1(gd + 1);', ''),
    ('dup_k', 'if (p) { f0(); f2(1, 2); } else { f1(ge + 1); f2(1, 2); }', ''),
    ('shared_k', 'if (p) { f0(); } else { f1(ge + 1); } f2(1, 2);', ''),
    ('dup2', 'if (p) { f1(gd + 1); f1(ge + 1); } else { f1(gf + 1); f1(gd + 1); f1(ge + 1); }', ''),
]
F['L_xjump2'] = [
    ('none', '', ''),
    ('dup', 'if (p) { f0(); gs.a = gd + 1; } else { gs.b = ge + 1; gs.c = gf + 1; gs.a = gd + 1; }', ''),
    ('shared', 'if (p) { f0(); } else { gs.b = ge + 1; gs.c = gf + 1; } gs.a = gd + 1;', ''),
    ('dupgoto', 'if (p) { f0(); goto t; } gs.b = ge + 1; gs.c = gf + 1; t: gs.a = gd + 1;', ''),
    ('dupret', 'if (p) { f0(); gs.a = gd + 1; return; } gs.b = ge + 1; gs.c = gf + 1; gs.a = gd + 1;', ''),
    ('dup1', 'if (p) { f0(); gs.a = gd + 1; } else { gs.b = ge + 1; gs.a = gd + 1; }', ''),
    ('dup1s', 'if (p) { f0(); } else { gs.b = ge + 1; } gs.a = gd + 1;', ''),
]

# M. constants materialised in registers, CSE reuse, switch arm order
F['M_const'] = [
    ('none', '', ''),
    ('k1shl', 'f1(1 << gd);', ''),
    ('kzero2', 'gs.a = 0; gs.b = 0; gs.c = 0;', ''),
    ('kbig2', 'gs.a = 0x12345; gs.b = 0x12345;', ''),
    ('cse_reuse', 'gs.a = gps->b; gs.c = gps->d;', ''),
    ('cse_reuse3', 'gs.a = gps->b; gs.c = gps->d; gs.d = gps->a;', ''),
    ('sw_l', 'switch (gd) { case 1: f1(ge + 1); break; case 2: f1(gf + 1); break; }', ''),
    ('sw_r', 'switch (gd) { case 2: f1(gf + 1); break; case 1: f1(ge + 1); break; }', ''),
    ('sw3', 'switch (gd) { case 1: f1(ge + 1); break; case 2: f1(gf + 1); break; case 3: f1(ga + 1); break; }', ''),
]
