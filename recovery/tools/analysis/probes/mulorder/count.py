#!/usr/bin/env python3
"""count.py: is the `y * G` operand order a counter of the function's locals? (MATCHING_GUIDE 3.4, round 54)
Straight-line probes of N blocks `{ int x = rnd(); int y = rnd(); use(loc(x, y)->v); use2(x, y); }` with a prefix:
prints per function the form of each site, L = `mov r,[G]; imul r,y`, M = `mov r,y; imul r,[G]`, m = y already in
the destination (`imul r,[G]`), and the index of the first non-L site.
Usage: uv run python count.py   (FE_PFX_BASE, default 21)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = ('#include "probe.h"\nstruct Tile { int v; int w; int z; };\nextern Tile T[];\nextern int G;\n'
     'int rnd(int); void use(int); void use2(int, int);\n'
     'inline Tile *loc(int x, int y) { return &T[(x >> 1) + y * G]; }\n'
     'inline int hl(int q) { int t = q + 1; return t; }\n')
blk = lambda q: '  { int x = rnd(%d); int y = rnd(%d); use(loc(x, y)->v); use2(x, y); }\n' % (2 * q, 2 * q + 1)
B = ''.join(blk(q) for q in range(20))
P = {
 'base': '',
 'dead4': ''.join('  { int a = rnd(%d); }\n' % q for q in range(4)),            # dead defs count
 'decl4': '  int a0, a1, a2, a3;\n',                                          # unreferenced declarations do not
 'decl_use_end4': None,                                                      # declared first, defined after: no
 'zero4': ''.join('  { int a = %d; }\n' % q for q in range(4)),                 # constant dead defs count
 'inl4': ''.join('  { int a = hl(%d); }\n' % q for q in range(4)),             # inline-result defs count here (not in alien_fauna)
 'glob4': ''.join('  { int a = G + %d; }\n' % q for q in range(4)),           # so do G loads (not in alien_fauna)
 'inlparam4': ''.join(  # inline parameters bound to expressions do not count
   '  use(loc(rnd(%d), rnd(%d))->v);\n' % (900 + q, 950 + q) for q in range(4)),
}
fns = []
for k, p in P.items():
    if p is None:
        fns.append('void t_%s(int n) {\n int a0, a1, a2, a3;\n%s a0 = rnd(1); a1 = rnd(2); a2 = rnd(3); a3 = rnd(4); use(a0 + a1 + a2 + a3);\n}\n' % (k, B))
    else:
        fns.append('void t_%s(int n) {\n%s%s}\n' % (k, p, B))
fns.append('void t_after20(int n) {\n%s%s}\n' % (B, ''.join('  { int a = rnd(%d); int b = rnd(%d); use2(a, b); }\n' % (900 + q, 950 + q) for q in range(20))))


def forms(lines):
    out = ''
    for i, l in enumerate(lines):
        m = re.match(r'imul\s+(\w+), (.*)$', l)
        if not m:
            continue
        d, s = m.groups()
        if '?G@@' in s:
            k = 'm'
            for u in lines[max(0, i - 3):i][::-1]:
                if re.match(r'mov\s+%s, (e\w\w|DWORD PTR .*\[ebp.*\])$' % d, u):
                    k = 'M'; break
                if re.match(r'\w+\s+%s,' % d, u):
                    break
            out += k
        elif any(re.match(r'mov\s+%s, DWORD PTR \?G@@' % d, u) for u in lines[max(0, i - 3):i]):
            out += 'L'
    return out


asm, _ = ib.compile_asm(None, PFX, text=H + ''.join(fns))
for name, sym, lines in ib.functions(asm):
    n = name.split('(')[0].split()[-1]
    if n.startswith('t_'):
        f = forms(lines)
        print('%-16s %-26s first non-L at %s' % (n, f, next((i for i, c in enumerate(f) if c != 'L'), None)))
