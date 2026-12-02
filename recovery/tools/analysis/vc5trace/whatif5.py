#!/usr/bin/env python3
"""whatif5.py: compile a unit through the traced VC5 back end with a hook script (typically `poke=` edits of the
scheduler's or allocator's data at a breakpoint) and score one function against the image with fe.

  uv run python whatif5.py <scratch> <unit> <0xADDR> <script.cfg> [--src ALT.cpp] [--rows]

The script gets the function gate prepended (`fn <symbol>` and the IL-read hook), so its hooks fire only
inside that function. Prints fe's summary line (and the differing rows with --rows). An experiment, not a
source change: it shows whether a decision changed inside the compiler would give the image's code."""
import sys, os, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import run5, vc5trace
sys.path.insert(0, os.path.join(run5.R, 'recovery', 'tools'))
import fe
from match_recovery.pe_coff import Coff


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch'); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('cfg')
    ap.add_argument('--src'); ap.add_argument('--rows', action='store_true')
    a = ap.parse_args()
    src = os.path.abspath(a.src) if a.src else run5.R + '/' + a.unit
    text = open(src, encoding='latin-1').read()
    sym = vc5trace.resolve(text, int(a.addr, 16))
    fnrva = vc5trace.HOOKS['fn'][0]
    fnrva = vc5trace.SP3.get(fnrva, fnrva) if vc5trace.is_sp3(a.scratch) else fnrva
    cfg = 'fn %s\nb %x fn g [[eax]+18]:s\n' % (sym, fnrva) + open(a.cfg).read()
    log, obj, asm = run5.compile(a.scratch, cfg, src, unit=a.unit, tag='wi', fa=True)   # same allocations as vc5trace.py, so node addresses repeat
    r = fe.evaluate(Coff(open(obj, 'rb').read()), text, int(a.addr, 16))
    if 'error' in r: print(r); return
    print('WHATIF %s diff=%d img=%d ours=%d pokes=%d' % (a.addr, r['diff'], r['img'], r['ours'], open(log).read().count(' poke ')))
    if a.rows:
        for k, o, c in r['rows']:
            if k != '  ': print(k, o and '%x %s %s' % (o[0], o[1], o[2] if len(o) > 2 else ''), '|', c and '%x %s' % (c[0], c[1]))


if __name__ == '__main__':
    main()
