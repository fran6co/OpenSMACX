#!/usr/bin/env python3
"""run.py: base/index register order of two-register address operands `[r1+r2+K]` (MATCHING_GUIDE 3.4,
"Two-register address operand order").

Each family compiles one function per prefix P (`P; SITE`) and prints, per two-register memory operand of
the SITE part, which web is printed first: `B` when the first register holds the family's designated
"base" value (pointer / struct-row address), `i` when it holds the index.  Families cover a global struct
array row plus element (`G[f].q[p]`, PlayersData-style), a pointer local plus int (`a[i]`, `i[a]`,
`*(a+i)`), a member array of `this` (`text_[k]`), and the vtordisp-like `[this + reg - 4]` store.
Usage: uv run python run.py [family...]   (FE_PFX_BASE, default 21)"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
H = '''
struct P { int a[0x100]; int q[64]; int act[64]; char pad[0x34]; };
extern P G[8];
struct E { virtual void redraw(); char pad[0xa10]; char text_[256]; int f1, f2, f3, f4, f5, f6, f7, f8; int k1, k2;
  %s };
void u(int); void w(int*); extern int G1, G2, G3; int r(int);
'''
PRE = [('none', ''), ('u(G1)', 'u(G1);'), ('u(G1);u(G2)', 'u(G1); u(G2);'), ('u(G1)..G3', 'u(G1); u(G2); u(G3);'),
       ('u(f+1)', 'u(f + 1);'), ('u(f+1)x2', 'u(f + 1); u(p + 1);'), ('u(f+1)x3', 'u(f + 1); u(p + 1); u(f + 2);'),
       ('if(f<0)', 'if (f < 0) u(1);'), ('if(f<0)x2', 'if (f < 0) u(1); if (p < 0) u(2);'),
       ('u(r(1))', 'u(r(1));'), ('u(G[0].q[0])', 'u(G[0].q[0]);'), ('u(G[f].a[0])', 'u(G[f].a[0]);'),
       ('u(G[1].a[p])', 'u(G[1].a[p]);'), ('for<4', 'for (int i = 0; i < 4; ++i) u(i);'),
       ('for 4>', 'for (int i = 0; 4 > i; ++i) u(i);'), ('do<4', 'int i = 0; do u(i); while (++i < 4);')]
FAM = {
    # G[f].q[p] read, then store, then read of a second array (design_workshop)
    'grow': ('', 'u(G[f].q[p]); G[f].act[p] = 1; u(G[f].q[p + 1]);', r'\[(\w+)\*?\d*\+(\w+)\*?\d*\+_G\+\d+\]|\[(\w+)\+(\w+)\+\d*\]'),
    # pointer local + int index
    'ptr': ('', 'int *a = &G[f].q[0]; u(a[p]); w(a); u(a[p + 1]);', None),
    'ptr_i[a]': ('', 'int *a = &G[f].q[0]; u(p[a]); w(a); u((p + 1)[a]);', None),
    'ptr_*': ('', 'int *a = &G[f].q[0]; u(*(a + p)); w(a); u(*(a + p + 1));', None),
    'ptr_i+a': ('', 'int *a = &G[f].q[0]; u(*(p + a)); w(a); u(*(p + 1 + a));', None),
}
INMEM = {
    # member char array of this indexed by an int parameter
    'mem': 'u(text_[f]); f1 = 2; u(text_[p]);',
    'mem_vt': 'int *z = (int *)this; z[f + 0] = f - 0x18; w(z); z[f + 0] = f - 0xa30;',
}


def regs(line):
    m = re.search(r'\[([^\]]*)\]', line)
    if not m:
        return None
    parts = [x for x in m.group(1).split('+') if re.fullmatch(r'e[a-z]{2}(\*\d)?', x)]
    return parts if len(parts) == 2 else None


def pattern(lines):
    out = []
    for l in lines:
        rr = regs(l)
        if rr:
            out.append('%s+%s' % tuple(rr))
    return ' '.join(out)


def run(fams):
    src = H % ''.join('int m%s_%d(int f, int p);' % (k, j) for k in INMEM for j in range(len(PRE)))
    names = []
    for fam in fams:
        if fam in FAM:
            for j, (pn, p) in enumerate(PRE):
                n = '%s_%d' % (fam.replace('[', '').replace(']', '').replace('*', 'S').replace('+', 'P'), j)
                src += 'int x%s(int f, int p) { %s %s return 0; }\n' % (n, p, FAM[fam][1])
                names.append((fam, pn, 'x' + n))
        else:
            for j, (pn, p) in enumerate(PRE):
                src += 'int E::m%s_%d(int f, int p) { %s %s return 0; }\n' % (fam, j, p, INMEM[fam])
                names.append((fam, pn, 'm%s_%d' % (fam, j)))
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0].split('::')[-1]: L for n, s, L in ib.functions(asm)}
    for fam, pn, n in names:
        print('%-9s %-14s %s' % (fam, pn, pattern(F[n])))


if __name__ == '__main__':
    run(sys.argv[1:] or list(FAM) + list(INMEM))
