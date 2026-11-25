# variants for run.py: body text after the prologue `int x = r1(a); int y = r1(b); int z = r1(c);`
C0 = 'case 0: use(10); if (x) { use(11); } %s'
C1 = 'case 1: use(20); if (y) %s use(21); %s'
C2 = 'case 2: use(30); if (z) { use(31); } else { use(32); } %s'
C3 = 'case 3: use(40); a = 7; continue;'
C4 = 'case 4: use(50); if (x) { use(51); } %s'
C5 = 'case 5: use(60); return 1;'
CD = 'default: use(70); if (y) %s use(71); if (z) { use(72); } %s'
R = 'return 0;'
B = 'break;'
def sw(cases, after=''):
    return 'for (;;) { switch (a) { %s } %s }' % (' '.join(cases), after)
V = {
 'sw_ret':  sw([C0 % R, C1 % (R, R), C2 % R, C3, C4 % R, C5, CD % (R, R)]),
 'sw_brk':  sw([C0 % B, C1 % (B, B), C2 % B, C3, C4 % B, C5, CD % (B, B)], R),
 # breaks but guards still return
 'sw_brk_g': sw([C0 % B, C1 % (R, B), C2 % B, C3, C4 % B, C5, CD % (R, B)], R),
 # returns but guards break
 'sw_ret_g': sw([C0 % R, C1 % (B, R), C2 % R, C3, C4 % R, C5, CD % (B, R)], R),
 # plain if-chain, no loop
 'chain':   'if (a == 0) { use(10); if (x) { use(11); } return 0; } if (a == 1) { use(20); if (y) return 0; use(21); return 0; } '
            'if (a == 2) { use(30); if (z) { use(31); } else { use(32); } return 0; } if (a == 4) { use(50); if (x) { use(51); } return 0; } '
            'if (a == 5) { use(60); return 1; } use(70); if (y) return 0; use(71); if (z) { use(72); } return 0;',
}
def fill(k, n):
    return ' '.join('use(%d);' % (k * 100 + i) for i in range(n))
def big(ncase, nfill, form='ret'):
    cs = []
    for k in range(1, ncase + 1):
        if form == 'ret':
            cs.append('case %d: %s if (x == %d) { use(%d); } return 0;' % (k, fill(k, nfill), k, k))
    return sw(cs + ['default: use(9); if (y) { use(8); } return 0;'])
for n in (4, 8, 16):
    for f in (0, 10, 40):
        V['big%d_%d' % (n, f)] = big(n, f)
G0 = 'if (r1(9)) return 0; '
OR = 'if (r1(7) || r1(8)) return 0; '
V['g_sw'] = G0 + V['sw_ret']
V['or_sw'] = OR + V['sw_ret']
V['g_or_sw'] = G0 + OR + V['sw_ret']
V['g_chain'] = G0 + V['chain']
V['or_chain'] = OR + V['chain']
V['g_big8'] = G0 + V['big8_10']
V['or_big8'] = OR + V['big8_10']
# goody_box skeleton
GHEAD = 'int retry = 0; int k; if (r1(9)) return 0; if (x) { k = r1(1); } else { reroll: k = r1(5); if (!retry) retry = 1; else if (retry > 2) return 0; else if (retry == 2) retry = 3; } '
GC0 = 'case 0: use(10); if (z) { use(11); } return 0;'
GC1 = 'case 1: if (y) goto reroll; use(20); if (z) { use(21); } return 0;'
GC5 = 'case 5: if (y) { k = 7; continue; } use(50); if (z) { if (y) { use(51); } else { use(52); } return 0; } if (x) goto reroll; use(53); '
GC6 = 'case 6: if (y) goto reroll; use(60); if (z) { use(61); } return 0;'
GC9 = 'case 99: use(99); return 1;'
GCD = 'default: if (retry > 1) return 0; if (y) goto reroll; use(90); if (r1(3) && !retry) { retry = 2; goto reroll; } return 0;'
def gsk(*cs):
    return GHEAD + 'for (;;) { if (r1(4)) k = 99; switch (k) { %s } }' % ' '.join(cs)
V['gb'] = gsk(GC0, GC1, GC5, GC6, GC9, GCD)
V['gb_nohead'] = 'int k = r1(5); int retry = 0; ' + 'for (;;) { if (r1(4)) k = 99; switch (k) { %s } }' % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD.replace('goto reroll', 'k = 3; continue')]).replace('goto reroll;', '{ k = 3; continue; }')
V['gb_noguard'] = V['gb'].replace('if (r1(9)) return 0; ', '')
V['gb_nogoto'] = V['gb'].replace('goto reroll;', '{ k = 3; continue; }')
# ablations of gb (host: first = case 0 u11, last = case 6 u61)
H2 = 'int retry = 0; int k; if (x) { k = r1(1); } else { reroll: k = r1(5); if (!retry) retry = 1; else if (retry == 2) retry = 3; } '
H3 = 'int retry = 0; int k = r1(1); if (0) { reroll: k = r1(5); retry++; } '
LOOP = 'for (;;) { if (r1(4)) k = 99; switch (k) { %s } }'
LOOP2 = 'for (;;) { switch (k) { %s } }'
GCD2 = 'default: use(90); if (z) { use(91); } return 0;'
GCD3 = 'default: if (y) goto reroll; use(90); if (r1(3) && !retry) { retry = 2; goto reroll; } return 0;'
GC5b = 'case 5: use(50); if (z) { if (y) { use(51); } else { use(52); } return 0; } if (x) goto reroll; use(53); '
V['ab_h2'] = H2 + LOOP % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD])
V['ab_h3'] = H3 + LOOP % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD])
V['ab_h3l2'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD])
V['ab_h3d2'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD2])
V['ab_h3d3'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD3])
V['ab_h3c5'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC5b, GC6, GC9, GCD2])
V['ab_h3n9'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC5b, GC6, GCD2])
V['ab_h3n5'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC6, GCD2])
V['ab_nolp'] = H3 + 'switch (k) { %s }' % ' '.join([GC0, GC1, GC6, GCD2])
V['ab_nolp_nogo'] = 'int k = r1(1); switch (k) { %s }' % ' '.join([GC0, GC1.replace('goto reroll', 'return 2'), GC6.replace('goto reroll', 'return 2'), GCD2])
GC0s = 'case 0: { int q = r1(10); g2 += q; if (z) { use(11); } return 0; }'
GC1s = 'case 1: { if (y) goto reroll; int q = r1(20); g2 += q; if (z) { use(21); } return 0; }'
GC6s = 'case 6: { if (y) goto reroll; int q = r1(60); g2 += q; if (z) { use(61); } return 0; }'
V['sc_d3'] = H3 + LOOP2 % ' '.join([GC0s, GC1s, GC5, GC6s, GC9, GCD3])
V['sc_d2'] = H3 + LOOP2 % ' '.join([GC0s, GC1s, GC5, GC6s, GC9, GCD2])
V['ns_d3'] = H3 + LOOP2 % ' '.join([GC0, GC1, GC5, GC6, GC9, GCD3])
G1 = 'if (r1(9)) return 0; '
V['scg_d3'] = G1 + V['sc_d3']
V['big16_100'] = big(16, 100)
V['big24_60'] = big(24, 60)
V['big30_10'] = big(30, 10)
V['tc_d3'] = H3 + LOOP2 % ' '.join([s.replace('use(11)', 'use(11); w.f(11)').replace('use(21)', 'use(21); w.f(21)').replace('use(61)', 'use(61); w.f(61)') for s in [GC0, GC1, GC5, GC6, GC9, GCD3]])
V['tc_big8'] = big(8, 10).replace('); } return 0;', '); w.f(1); } return 0;')
def brk(s):
    return s.replace('return 0;', 'break;')
LOOPB = 'for (;;) { switch (k) { %s } return 0; }'
LOOPB2 = 'for (;;) { switch (k) { %s } break; } return 0;'
CS = [GC0, GC1, GC5, GC6, GC9, GCD3]
V['b_all'] = H3 + LOOPB % ' '.join(brk(s) for s in CS)
V['b_all2'] = H3 + LOOPB2 % ' '.join(brk(s) for s in CS)
V['b_c5'] = H3 + LOOPB % ' '.join([GC0, GC1, brk(GC5), GC6, GC9, GCD3])
V['b_c0'] = H3 + LOOPB % ' '.join([brk(GC0), GC1, GC5, GC6, GC9, GCD3])
V['b_d'] = H3 + LOOPB % ' '.join([GC0, GC1, GC5, GC6, GC9, brk(GCD3)])
def bigl(ncase, nloop, goto=True):
    cs = []
    for k in range(1, ncase + 1):
        lp = ('for (int i%d = 0; i%d < 9; i%d++) { if (ga[i%d] == %d) %s } ' % (k, k, k, k, k, 'goto reroll;' if goto else 'g2++;')) if k <= nloop else ''
        cs.append('case %d: { %suse(%d); if (x == %d) { use(%d); } return 0; }' % (k, lp, k * 100, k, k))
    return H3 + LOOP2 % ' '.join(cs + ['default: use(9); if (y) { use(8); } return 0;'])
for n in (0, 2, 4, 6, 8, 12):
    V['lp%d' % n] = bigl(12, n)
    V['lpn%d' % n] = bigl(12, n, False)
