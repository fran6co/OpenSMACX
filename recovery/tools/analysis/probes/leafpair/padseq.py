#!/usr/bin/env python3
"""padseq.py <unit> <addr> <line|BLOCKNAME> <nmax> <spec>..: insert 0..nmax-1 prototypes before source line <line>
(1-based) of the unit, or set the unit's pad block `void BLOCKNAME<k>();` to 0..nmax-1 lines, and print fe rows and
seq.py's differing load count per count (does the load order follow the symbol counter?)."""
import sys, os, concurrent.futures as cf
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import seq, fe
unit, addr, line, nmax = sys.argv[1], int(sys.argv[2], 16), sys.argv[3], int(sys.argv[4])
specs = []
for sp in sys.argv[5:]:
    ss, rest = sp.rsplit(':', 1); off, ia = rest.split('@'); specs.append((ss, int(off, 16), int(ia, 16)))
u = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
L = open(fe.R + '/' + u, encoding='latin-1').read().split('\n')
blk = None if line.isdigit() else line
if blk:
    idx = [k for k, l in enumerate(L) if l.startswith('void %s' % blk) and l.endswith('();')]
    line = idx[0] + 1; L = [l for k, l in enumerate(L) if k not in idx]
else: line = int(line)
base = int(os.environ.get('FE_PFX_BASE', '20')); jobs = int(os.environ.get('FE_JOBS', '6'))
scr = os.environ.get('PADSEQ_DIR', '/tmp')
def one(n):
    p = '%s/padseq_%d_%s' % (scr, n, os.path.basename(u))
    open(p, 'w', encoding='latin-1').write('\n'.join(L[:line - 1] + [('void %s%d();' % (blk, k)) if blk else ('void padseq_%d_%d();' % (n, k)) for k in range(n)] + L[line - 1:]))
    o, i, err = seq.run(unit, addr, specs, p, str(base + n % jobs))
    if err: return n, err
    o = ''.join(x[1] for x in o); i = ''.join(x[1] for x in i)
    c, _ = fe.compile_unit(u, p, str(base + n % jobs))
    r = fe.evaluate(c, open(p, encoding='latin-1').read(), addr)
    return n, (sum(a != b for a, b in zip(o, i)) if len(o) == len(i) else 'len'), o, 'rows=%s' % r.get('diff')
with cf.ThreadPoolExecutor(jobs) as ex:
    for r in ex.map(one, range(nmax)): print(*r)
