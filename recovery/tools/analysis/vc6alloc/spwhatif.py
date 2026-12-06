#!/usr/bin/env python3
"""spwhatif.py: what-ifs on the frame-slot packer replay of one traced function (w2v r148-r149, BACKEND 106.35).

    spwhatif.py table LOG ASM FE FSYM        every memory symbol in walk order: kind, size, count, our home, the image
                                             home(s) bound on fe rows, interference set
    spwhatif.py what  LOG ASM FE FSYM [--top N]
                                             every single walk move (a local to any position, same size) and every single
                                             added interference pair that lowers (membership moves, order inversions)
                                             against the image homes

LOG/ASM/FE are the files `slotpack.py need` (slotmodel.run_trace) leaves in the lane's vc6trace scratch
(`<main>/.opensmacx/work/vc6trace/l<lane>/trace/<unit>_<addr>.{log,asm,fe}`); FSYM is the decorated name.
Use: a walk move that clears the moves names a count or last-reference fact; an interference pair names a live
range that must overlap (in goody_box, `pick`-`kind`: `own_dist` written into `pick`, a role variable). Then probe
the natural spelling with `slotpack.py need --src` and fe. Screen only: the replay keeps the traced walk otherwise.
"""
import sys, os, copy, argparse
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import slotmodel as SM
import slotpack as SP


def load(log, asm, fe, fsym):
    P = SM.parse_log(log); syms = P['syms']; kw = SM.opts(P); d = SM.replay(syms, **kw)
    lo_ = SM.listing_offsets(asm, fsym)
    img, lines = SM.image_offsets(fe, asm, fsym, lo_)
    homes = SM.param_homes(asm, fsym)
    dr = SM.resolve_params(dict(d, offs=dict(d['offs'])), syms, homes)
    target, _ = SM.bind(img, lines, lo_, syms, dr, SM.symlines(log, asm, fsym))
    imgoff = {k: v.most_common(1)[0][0] for k, v in target.items()}
    return syms, kw, imgoff, target, dr


def score(syms, kw, imgoff, order=None):
    return SP.nmoves(syms, SM.replay(syms, order=order, **kw), imgoff)


def addintf(syms, a, b):
    S = copy.deepcopy(syms)
    for s in S:
        if s['idx'] == a: s['intf'] = set(s['intf']) | {b}
        if s['idx'] == b: s['intf'] = set(s['intf']) | {a}
    return S


def cmd_table(a):
    syms, kw, imgoff, target, dr = load(a.log, a.asm, a.fe, a.fsym)
    N = SP.names(syms)
    for s in syms:
        i = s['idx']; t = target.get(i)
        print('%-3d %-16s k%d sz%-4d c%-4d ours %-8s img %-16s intf %s' % (
            i, N[i], s['kind'], s['size'], s['count'], dr['offs'].get(i), dict(t) if t else '-',
            ','.join(sorted(N[j] for j in s['intf'] if j in N))))


def cmd_what(a):
    syms, kw, imgoff, _, _ = load(a.log, a.asm, a.fe, a.fsym)
    N = SP.names(syms); Sx = {s['idx']: s for s in syms}
    cur = [s['idx'] for s in syms]
    base = score(syms, kw, imgoff)
    print('base: %d moves, %d inversions' % divmod(base, 10000))
    best = {}
    for x in [i for i in cur if Sx[i]['kind'] != 5]:
        for p in range(len(cur)):
            o = [i for i in cur if i != x]; o.insert(p, x)
            nb = o[p + 1] if p + 1 < len(o) else None
            if o == cur or (nb is not None and Sx[nb]['size'] != Sx[x]['size']):
                continue
            n = score(syms, kw, imgoff, o)
            if n < base and (x not in best or n < best[x][0]):
                best[x] = (n, 'walk %s (count %d) before %s' % (N[x], Sx[x]['count'], N[nb] if nb is not None else 'END'))
    for n, d in sorted(best.values())[:a.top]:
        print('  %d moves, %d inversions: %s' % (divmod(n, 10000) + (d,)))
    res = []
    ids = [i for i in cur if i in imgoff]
    for x in ids:
        for y in ids:
            if x < y and y not in Sx[x]['intf'] and x not in Sx[y]['intf']:
                n = score(addintf(syms, x, y), kw, imgoff)
                if n < base:
                    res.append((n, 'interference %s - %s' % (N[x], N[y])))
    for n, d in sorted(res)[:a.top]:
        print('  %d moves, %d inversions: %s' % (divmod(n, 10000) + (d,)))


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd', required=True)
    for c in ('table', 'what'):
        p = sp.add_parser(c)
        for f in ('log', 'asm', 'fe', 'fsym'):
            p.add_argument(f)
        p.add_argument('--top', type=int, default=12)
    a = ap.parse_args()
    {'table': cmd_table, 'what': cmd_what}[a.cmd](a)


if __name__ == '__main__':
    main()
