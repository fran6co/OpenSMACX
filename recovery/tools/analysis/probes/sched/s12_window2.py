#!/usr/bin/env python3
"""s12_window2.py: where is the scheduling-window boundary? For M stores in an earlier block (ended by
`if (y) return;`) and K stores in front of `Sd(20); IE(&d->state, 3);`, print the form of the IE site
(A = `mov; push 3; add; push`, p = `push 3` left first, i.e. a window boundary between push 3 and the load,
B = `mov; add; push 3; push`) for K = 0..KMAX, one row per M."""
import os, sys, re
import run
H = '''extern "C" __declspec(dllimport) long __stdcall IE(long *, long);
extern "C" void __stdcall Sd(int); extern int g[256];
struct D { char pad[0x94]; int prog; long state; int flags; };
struct R { D *d; int x; int y; %s };
'''
KMAX = int(os.environ.get('KMAX', '100'))
MS = [int(x) for x in os.environ.get('MS', '0,1,2,3,5,10').split(',')]
FILL = os.environ.get('FILL', 'g[%d] = x;')
def form(s):
    if re.match(r'mov (\w+), d \[esi\]; push 3; add', s): return 'A'
    if re.match(r'mov (\w+), d \[esi\]; add \w+, 152; push 3', s): return 'B'
    if re.match(r'push 3; mov', s): return 'p'
    return '?'
for M in MS:
    src = ''; decl = ''
    for k in range(KMAX):
        decl += 'void b%d();' % k
        pre = ''.join(FILL % (200 + i) for i in range(M)) + ' if (y) return; ' if M else ''
        src += 'void R::b%d() { %s %s Sd(20); IE(&d->state, 3); }\n' % (k, pre, ''.join(FILL % i for i in range(k)))
    p = os.environ.get('SCHED_TMP', '/tmp') + '/s12_gen_%d.cpp' % M
    open(p, 'w').write(H % decl + src)
    res = {}
    for name, ins in run.compile_fns(p, os.environ.get('FE_PFX_BASE', '0'), uv='--uv' in sys.argv):
        t = '; '.join(ins)
        m = re.search(r'call _Sd@4; (.*?)call', t)
        res[name] = form(m.group(1)) if m else '?'
    row = ''.join(res.get('R::b%d' % k, '?') for k in range(KMAX))
    print('M=%-3d %s  %s' % (M, row, [k for k, c in enumerate(row) if c != 'A']))
