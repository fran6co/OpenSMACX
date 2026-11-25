#!/usr/bin/env python3
"""symwrap.py: `int x = r(1); int y = r(2); u(Gb[x + y]);` after N other webs created first (KIND):
  loc  `int aK = r(K+10); u(aK);` (named locals), tmp `u(r(K+10) + G1);` (temporaries only),
  ld   `u(G1 + K);`.  Prints per N `y` when the later-defined local y is printed first (the measured default)
and `x` otherwise: a flip means the key is modular, not a plain creation order.
SITE=<code> replaces the site (u(x) must be the second push after the access).
Usage: uv run python symwrap.py [loc|tmp|ld] [NMAX]"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
KIND = sys.argv[1] if len(sys.argv) > 1 else 'loc'
SITE = os.environ.get('SITE', 'int x = r(1); int y = r(2); u(Gb[x + y]); u(x); u(y);')
NMAX = int(sys.argv[2]) if len(sys.argv) > 2 else 70
H = 'extern unsigned char Gb[4096]; void u(int); int r(int); extern int G1, G2;\n'
ST = {'loc': 'int a%d = r(%d); u(a%d);', 'tmp': 'u(r(%d) + G1);', 'ld': 'u(G1 + %d);'}
if __name__ == '__main__':
    src = H
    for n in range(NMAX):
        pad = ''
        for k in range(n):
            pad += ST[KIND] % ((k, k + 10, k) if KIND == 'loc' else (k + 10,))
        src += 'void c%d() { %s %s }\n' % (n, pad, SITE)
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0]: L for n, s, L in ib.functions(asm)}
    out = ''
    for n in range(NMAX):
        L = F['c%d' % n]
        i = [j for j, l in enumerate(L) if 'Gb@@' in l][0]
        acc = re.search(r'\[([^\]]*)\]', L[i]).group(1)
        pushes = [re.match(r'push\s+(e\w\w)$', l).group(1) for l in L[i:] if re.match(r'push\s+(e\w\w)$', l)]
        out += 'x' if acc.split('+')[0] == pushes[1] else 'y'
        if os.environ.get('SHOW'): print(n, acc, pushes)
    print(KIND, out)
