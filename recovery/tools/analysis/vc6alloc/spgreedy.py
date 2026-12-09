#!/usr/bin/env python3
"""spgreedy.py: multi-step walk moves on the frame-slot packer replay (nm r105, 2026-12-09).

    spgreedy.py LOG ASM FE FSYM [--steps N]

Same inputs as `spwhatif.py what` (the lane's vc6trace scratch after `slotpack.py need`). spwhatif scores single
walk moves; a membership fix that needs two symbols to move (a founder walked earlier so a later symbol joins its slot)
shows only as a sequence. Each step applies the walk move (one symbol to any position before a same-size symbol, or
to the end) that lowers the replay's score most (membership moves first, then order inversions) and prints it, until
no move lowers it or N steps. Screen only: the steps name walk facts (count or tie order) to realise in source.
"""
import os, sys, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import spwhatif as W


def main():
    ap = argparse.ArgumentParser()
    for f in ('log', 'asm', 'fe', 'fsym'):
        ap.add_argument(f)
    ap.add_argument('--steps', type=int, default=6)
    a = ap.parse_args()
    syms, kw, imgoff, _, _ = W.load(a.log, a.asm, a.fe, a.fsym)
    N = W.SP.names(syms); Sx = {s['idx']: s for s in syms}
    cur = [s['idx'] for s in syms]
    base = W.score(syms, kw, imgoff, cur)
    print('base: %d moves, %d inversions' % divmod(base, 10000)); sys.stdout.flush()
    for st in range(a.steps):
        best = None
        for x in [i for i in cur if Sx[i]['kind'] != 5]:
            for p in range(len(cur)):
                o = [i for i in cur if i != x]; o.insert(p, x)
                nb = o[p + 1] if p + 1 < len(o) else None
                if o == cur or (nb is not None and Sx[nb]['size'] != Sx[x]['size']):
                    continue
                n = W.score(syms, kw, imgoff, o)
                if best is None or n < best[0]:
                    best = (n, o, 'walk %s (count %d) before %s' % (N[x], Sx[x]['count'], N[nb] if nb is not None else 'END'))
        if best is None or best[0] >= base:
            break
        base, cur = best[0], best[1]
        print('step %d: %d moves, %d inversions: %s' % ((st + 1,) + divmod(base, 10000) + (best[2],))); sys.stdout.flush()


if __name__ == '__main__':
    main()
