#!/usr/bin/env python3
"""dwsize.py: the design_workshop shape (dw.py) followed (or preceded) by N independent statements that do not
touch the loop.  Prints, per N, `R` when the row offset is printed first ([row+pid+K], the image) and `P`
when the induction value is ([pid+row+K], ours).  Usage: uv run python dwsize.py [after|before] [stmt]"""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
from dw import H, LOOP
PFX = os.environ.get('FE_PFX_BASE', '21')
STD = LOOP % dict(A='PlayersData[f].act[pid]', Q='PlayersData[f].que[pid]')
where = sys.argv[1] if len(sys.argv) > 1 else 'after'
stmt = sys.argv[2] if len(sys.argv) > 2 else 'u(G1);'
NS = range(0, int(os.environ.get('NMAX', '80')))
if __name__ == '__main__':
    src = H
    for n in NS:
        pad = stmt * n
        body = STD.replace('return 0;', pad + 'return 0;') if where == 'after' else pad + STD
        if where == 'after':
            body = body.replace('if (best >= 0) return exec(f, best);', 'if (best >= 0) return exec(f, best);')
        src += 'int s%d(int f, int mode) { %s }\n' % (n, body)
    asm, _ = ib.compile_asm(None, PFX, text=src)
    F = {n.split('(')[0]: L for n, s, L in ib.functions(asm)}
    out = ''
    for n in NS:
        L = F['s%d' % n]
        acc = [l for l in L if 'PlayersData' in l and '[' in l]
        m = re.search(r'\[(\w+)\+(\w+)\+2136\]', acc[0])
        a = m.group(1)
        # the induction register is the one stored to best (mov [best], reg) or compared; find via 'shl reg, 6'
        iv = [re.match(r'shl\s+(\w+), 6', l).group(1) for l in L if re.match(r'shl\s+\w+, 6$', l)]
        out += 'P' if iv and a == iv[0] else 'R'
    print(where, stmt, out)
