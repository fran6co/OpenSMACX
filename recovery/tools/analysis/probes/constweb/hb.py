# base_hurry 0x004F3FE0 shape: v = 0 next to a ternary `p < 0 ? -p : 0` and a call arm pushing 0,
# then arms redefining v.  Question: when does `v = 0` merge with the constant 0 (push v, cmp p,v)
# and where is its `xor` placed.
HDR = '''struct B { int f, g, m, n, q; short x, y; }; extern B *bc; extern int T[]; int vc(int, int, int *);
extern int SEL; int cf(int, int, int); int at(int, int, int, int);'''
SIG = 'void f()'
def mk(order, tern='p < 0 ? -p : 0', third='0', vdecl='int v = 0;', tail=''):
    parts = {
      'P': 'int p = bc->q;',
      'F': 'int fi = ' + tern + ';',
      'V': vdecl,
      'C': 'int cost = fi ? T[fi] : vc(p, SEL, ' + third + ');',
    }
    s = '  int fac = bc->f;\n  if (!bc->m) return;\n  ' + '\n  '.join(parts[k] for k in order)
    s += '''
  int sc = cf(fac, 1, -1) * cost;
  int y = bc->y; int x = bc->x;
  if (p >= 0) {
    if (at(fac, 16, x, y)) { if (p >= 64) v = G1 / ((G2 + 2) * 10); else if (G3 == 2) v = G1 / 25; }
    else v = G1 / 10;
  } else if (fi > 70) v = G2 / 4;
  use(v); use(sc); use(v - sc); ''' + tail
    return s
V = {
 'PFVC': mk('PFVC'),
 'PVFC': mk('PVFC'),
 'VPFC': mk('VPFC'),
 'PFCV': mk('PFCV'),
 'PFVC_null1': mk('PFVC', third='(int *)G3'),
 'PVFC_null1': mk('PVFC', third='(int *)G3'),
 'PVFC_tern1': mk('PVFC', tern='p < 0 ? -p : 1'),
 'PVFC_both': mk('PVFC', tern='p < 0 ? -p : 1', third='(int *)G3'),
 'PVFC_ifelse': mk('PVF C'.replace(' ', ''), tern='p < 0 ? -p : 0'),
}
