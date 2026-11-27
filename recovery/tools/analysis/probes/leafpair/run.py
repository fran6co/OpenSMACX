#!/usr/bin/env python3
"""run.py: which of two directly added memory leaves does VC6 load first / use as the add destination?
(consider_designs 0x5827EF `ai_power + ai_fight`, probe 0x5A001C/0x5A05D0 `MapRandSeed + turn`).
Usage: uv run python run.py [name ...]   (FE_PFX_BASE, default 21)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
import ib
PFX = os.environ.get('FE_PFX_BASE', '21')
HDR = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'hdr.h')).read()
V = {}
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'variants.py')).read())
if __name__ == '__main__':
    sel = sys.argv[1:] or list(V)
    src = HDR + ''.join('void f_%s(%s) { %s }\n' % (n, V[n][0], V[n][1]) for n in sel)
    asm, out = ib.compile_asm(None, PFX, text=src)
    if not asm:
        print(out); sys.exit(1)
    F = {f[0].split('(')[0].strip(): f[2] for f in ib.functions(asm)}
    for n in sel:
        L = [l for k, l in F.items() if k.endswith('f_' + n)][0]
        print('%-18s | %s' % (n, ' ; '.join(L)))
