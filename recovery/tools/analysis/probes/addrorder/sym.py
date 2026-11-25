#!/usr/bin/env python3
"""sym.py: base/index order of `[x+y+G]` (a byte global indexed by the sum of two register values) as a function
of which symbols x and y are: parameters in either order, locals declared or first assigned in either order,
compiler temporaries (CSE'd sums, strength-reduced induction values), spelling `x+y` vs `y+x`.
Prints the first-printed operand's role per case.  Usage: uv run python sym.py   (FE_PFX_BASE, default 21)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = 'extern unsigned char Gb[4096]; void u(int); int r(int); extern int G1, G2;\n'
# each case: (name, params, body).  The body marks x with u(0x111) and y with u(0x222) after the access, so
# their registers can be read from `push reg` before `call u` ... simpler: we compare to the regs that hold
# r(1) / r(2) results.
CASES = [
    ('params x,y  x+y', 'int x, int y', 'u(Gb[x + y]); u(x); u(y);'),
    ('params x,y  y+x', 'int x, int y', 'u(Gb[y + x]); u(x); u(y);'),
    ('params y,x  x+y', 'int y, int x', 'u(Gb[x + y]); u(x); u(y);'),
    ('locals x=r1 y=r2 x+y', 'int', 'int x = r(1); int y = r(2); u(Gb[x + y]); u(x); u(y);'),
    ('locals x=r1 y=r2 y+x', 'int', 'int x = r(1); int y = r(2); u(Gb[y + x]); u(x); u(y);'),
    ('decl y,x; x=r1 y=r2', 'int', 'int y; int x; x = r(1); y = r(2); u(Gb[x + y]); u(x); u(y);'),
    ('locals y=r2 x=r1', 'int', 'int y = r(2); int x = r(1); u(Gb[x + y]); u(x); u(y);'),
    ('decl x,y; y=r2 x=r1', 'int', 'int x; int y; y = r(2); x = r(1); u(Gb[x + y]); u(x); u(y);'),
    ('x=r1 y=r2 refs x2', 'int', 'int x = r(1); int y = r(2); u(x); u(Gb[x + y]); u(x); u(y);'),
    ('x=r1 y=r2 refs y2', 'int', 'int x = r(1); int y = r(2); u(y); u(Gb[x + y]); u(x); u(y);'),
    ('x=r1 y=r2 x=r3 (redef x)', 'int', 'int x = r(1); int y = r(2); x = r(3); u(Gb[x + y]); u(x); u(y);'),
    ('x=r1 y=r2 x+=G1', 'int', 'int x = r(1); int y = r(2); x += G1; u(Gb[x + y]); u(x); u(y);'),
    ('y=r2 x=r1 y+=G1', 'int', 'int y = r(2); int x = r(1); y += G1; u(Gb[x + y]); u(x); u(y);'),
    ('x=r1 loop y', 'int', 'int x = r(1); for (int y = 0; y < G1; ++y) { u(Gb[x + y]); u(x); u(y); }'),
    ('loop y; x=r1 inside', 'int', 'for (int y = 0; y < G1; ++y) { int x = r(1); u(Gb[x + y]); u(x); u(y); }'),
    ('param x, local y', 'int x', 'int y = r(2); u(Gb[x + y]); u(x); u(y);'),
    ('local y=r2, param x copy', 'int x', 'int y = r(2); int z = x; u(Gb[z + y]); u(z); u(y);'),
    ('x=r1 loop y=r2 start', 'int', 'int x = r(1); for (int y = r(2); y < G1; ++y) { u(Gb[x + y]); u(x); u(y); }'),
    ('x=r1 y=G2 while', 'int', 'int x = r(1); int y = G2; while (y < G1) { u(Gb[x + y]); u(x); u(y); ++y; }'),
    ('y=0 loop; x=r1 before', 'int', 'int y = 0; int x = r(1); for (; y < G1; ++y) { u(Gb[x + y]); u(x); u(y); }'),
    ('x=r1 y=r2 y++ after', 'int', 'int x = r(1); int y = r(2); u(Gb[x + y]); u(x); u(y); ++y; u(Gb[x + y]);'),
    ('x=r1 y=r2 x++ after', 'int', 'int x = r(1); int y = r(2); u(Gb[x + y]); u(x); u(y); ++x; u(Gb[x + y]);'),
]


def run():
    src = H
    for j, (k, par, body) in enumerate(CASES):
        if par == 'int':
            par = 'int'
        src += 'void c%d(%s) { %s }\n' % (j, par, body)
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0]: L for n, s, L in ib.functions(asm)}
    for j, (k, par, body) in enumerate(CASES):
        L = F['c%d' % j]
        acc = [re.search(r'\[([^\]]*)\]', l).group(1) for l in L if 'Gb@@' in l and '[' in l]
        # role: register pushed for u(x) is the first `push reg` after the access
        i = [n for n, l in enumerate(L) if 'Gb@@' in l][0]
        pushes = [re.match(r'push\s+(e\w\w)$', l).group(1) for l in L[i:] if re.match(r'push\s+(e\w\w)$', l)]
        xr = pushes[1] if len(pushes) > 1 else '?'
        first = acc[0].split('+')[0]
        print('%-26s %-18s first=%s' % (k, acc[0], 'x' if first == xr else 'y'))


if __name__ == '__main__':
    run()
