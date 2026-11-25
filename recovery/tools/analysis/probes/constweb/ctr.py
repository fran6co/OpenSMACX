# Loop counters `i = 0` against a zero web (pushes, memory compares, stores) live up to the loop.
# Question: does the counter's init coalesce with the zero web (no own xor, the zero takes the counter's
# register) or keep its own `xor`, and what makes the zero web form at all.
HDR = 'struct P { int a, b, c; }; extern P pl[]; extern int from;'
def mk(pre, loops=1, decl='int i;', init='i = 0', post='', between=''):
    s = '  ' + decl + '\n  ' + pre + '\n'
    for k in range(loops):
        s += '  for (%s; i < 16; ++i) { if (r2(pl[i].a, b)) break; }\n  if (i < 16) f2(i, c);\n  %s\n' % (init, between)
    return s + '  ' + post + '\n  return a;'
ZW = {
 'p2': 'f2(a, 0); f2(b, 0);',
 'p2c1': 'f2(a, 0); if (gx[1] == 0) use(b); f2(b, 0);',
 'p2c2': 'f2(a, 0); if (gx[1] == 0) use(b); if (gx[2] == 0) use(a); f2(b, 0);',
 's1p2': 'gx[3] = 0; f2(a, 0); f2(b, 0);',
 's2p2': 'gx[3] = 0; f2(a, 0); gx[4] = 0; f2(b, 0);',
 's1c1': 'gx[3] = 0; if (gx[1] == 0) use(b);',
 'c2': 'if (gx[1] == 0) use(b); if (gx[2] == 0) use(a);',
 'none': '',
}
V = {}
for zk, z in ZW.items():
    for L in (1, 2, 4):
        V['%s_L%d' % (zk, L)] = mk(z, L)
    V['%s_L2_u' % zk] = mk(z, 2, decl='unsigned i;')
    V['%s_L2_while' % zk] = mk(z, 2).replace('for (i = 0; i < 16; ++i) {', 'i = 0; while (i < 16) {').replace('break; }\n', 'break; ++i; }\n')
