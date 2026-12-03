#!/usr/bin/env python3
"""scope.py: does VC6 pool an address-taken local's frame slot with other locals, by the local's scope?
(w2b r61, gen_terrain_poly's [ebp-0x2c]; MATCHING_GUIDE "A function-scope address-taken local is never pooled".)
Each variant takes a local's address (bitmask(.., &offset, &mask) written out, take(&m), or the inline
has_fac-like hf from run.py) at function scope, in a { } block or inside the inline, then runs a loop
whose temporaries spill. Prints the /FAs frame offsets; shared slots show as one offset with several names.
Measured: function-scope address-taken locals keep their own slots (before or after the loop); block-scoped
and inline ones share with the spilled scalars (`mask/c`, `m2/i`).
Usage: uv run python scope.py   (FE_PFX_BASE, default 21)"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/inline')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ib
from run import slots, HDR, CALLEE
PFX = os.environ.get('FE_PFX_BASE', '21')
LOOP = ('  for (int i = 1; i < 8; ++i) { int a = ga[i]; int b = ga[i + 8]; int c = ga[i + 16]; int d = ga[i + 24];'
        ' use(a); use(b); use(c); use(d); use(a + b + c + d + i); }\n')
V = {
    'fn_bitmask':       '  int offset; int mask;\n  bitmask(5, &offset, &mask); use(Bs[s].fac[offset] & mask);\n' + LOOP,
    'fn_bitmask_after': '  int offset; int mask;\n' + LOOP + '  bitmask(5, &offset, &mask); use(Bs[s].fac[offset] & mask);\n',
    'fn_take':          '  int m2;\n  take(&m2); use(m2);\n' + LOOP,
    'blk_bitmask':      '  { int offset; int mask; bitmask(5, &offset, &mask); use(Bs[s].fac[offset] & mask); }\n' + LOOP,
    'blk_take':         '  { int m2; take(&m2); use(m2); }\n' + LOOP,
    'inline_hf':        '  use(hf(5, s));\n' + LOOP,
}

if __name__ == '__main__':
    for key, body in V.items():
        src = HDR + CALLEE['addr'] + 'void t_f(int s) {\n' + body + '}\n'
        asm, _ = ib.compile_asm(None, PFX, text=src)
        sl = slots(asm, 't_f')
        print('%-17s %s' % (key, ' '.join('%s:%d' % ('/'.join(v), k) for k, v in sorted(sl.items()))))
