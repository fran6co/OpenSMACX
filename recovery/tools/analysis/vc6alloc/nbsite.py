#!/usr/bin/env python3
"""nbsite.py: localize blocks where our pass-1 candidate count n_b may differ from the image's (gt2 r128).

  uv run python nbsite.py UNIT ADDR PKL SITECHECK_OUT [--cand RX ...] [--blocks LO-HI] [--all]

  PKL            a tracecorpus pickle with the function (prioscreen --out keeps them: DIR/BASE/<unit>.pkl)
  SITECHECK_OUT  output of nm4/idiom/sitecheck.py UNIT ADDR SRC <every line of the function> --pfx N
                 (per source line: OK = same mnemonics/immediates/memory shape with registers masked,
                 BAD = a row is unaligned or differs in form, NOROWS)
  --cand RX      also print, for each served/pass-1 candidate matching RX, the pass-1 priority terms per block
                 (refs x N x 2^depth, live-through -N x 2^depth) and whether that block's lines are all OK

Image-side n_b estimate: a block whose lines all check OK has the image's instruction forms. In that case every
candidate VC6 creates there from an instruction operand is the same: distinct temps, CSE'd addresses, constants held in
registers, reused loads. The image's n_b is then ours, except for candidates that emit no instruction of their own.
Those are the op-355 entries (loop-preheader pseudo-references, line None) and dead defs; they are listed separately as
'invisible'. A block with a BAD or unaligned line is where the source can create more or fewer candidates than the
image. Those are the blocks to look at for an n_b gap.
"""
import sys, os, re, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import passmodel


def parse_sc(path):
    v = {}
    for m in re.finditer(r'^== L(\d+) (OK|BAD|NOROWS)', open(path, errors='replace').read(), re.M):
        v[int(m.group(1))] = m.group(2)
    return v


def calibrate(B, off, sc):
    """trace lines vs listing lines: the shift (-3..3) that lands the most block lines on listing lines with rows
    (the trace's multi-line conditions were seen one line after the /FAsc listing's)"""
    tl = [x[3] + off + 1 for b in B for v in b['refs'].values() for x in v if len(x) > 3 and x[3] is not None]
    lo, hi = min(sc), max(sc)
    tl = [l for l in tl if lo <= l <= hi]
    score = {s: sum(1 for l in tl if sc.get(l + s) in ('OK', 'BAD')) for s in range(-3, 4)}
    return max(score, key=lambda s: (score[s], -abs(s)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('pkl'); ap.add_argument('sc')
    ap.add_argument('--cand', action='append', default=[])
    ap.add_argument('--blocks')
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    D = pickle.load(open(a.pkl, 'rb'))
    src = os.path.abspath(a.unit)
    import fe
    sym = fe.ident(open(src, encoding='latin-1').read(), int(a.addr, 16))[0]
    F = D.get(sym) or D[[k for k in D if k.startswith(sym)][0]]
    off = passmodel.line_offset(F, src)
    sc = parse_sc(a.sc)
    B = sorted((b for b in F['blocks'] if int(b['npass']) == 1), key=lambda b: b['num'])
    off += calibrate(B, off, sc) if sc else 0
    lo, hi = (map(int, a.blocks.split('-')) if a.blocks else (-1, 1 << 30))
    info = {}
    for b in B:
        lines = sorted({x[3] + off + 1 for v in b['refs'].values() for x in v if len(x) > 3 and x[3] is not None})
        vis = [k for k, v in b['refs'].items() if any(len(x) > 3 and x[3] is not None for x in v)]
        inv = [k for k in b['refs'] if k not in vis]
        verdicts = [sc.get(l, '?') for l in lines]
        st = 'BAD' if 'BAD' in verdicts else ('?' if '?' in verdicts and lines else ('OK' if lines else '-'))
        info[b['num']] = (b, lines, vis, inv, st)
        if not (lo <= b['num'] <= hi): continue
        if a.all or st != 'OK' or a.blocks:
            print('b%-4d d%d nb %-3d %-4s lines %s  vis %d inv %d%s' % (
                b['num'], b['depth'], b['nb'], st, ','.join(map(str, lines[:8])) + ('...' if len(lines) > 8 else ''),
                len(vis), len(inv), ('  [' + ' '.join(vis[:10]) + ']') if a.all or a.blocks else ''))
    for rx in a.cand:
        per = collections.defaultdict(dict)
        for b in B:
            for k, v in b['refs'].items():
                if re.search(rx, k):
                    w = [x[0] for x in v if x[0] >= 0]
                    if w: per[k][b['num']] = sum(w)
        for k, p in per.items():
            tot = 0; terms = []
            for n in range(min(p), max(p) + 1):
                if n not in info: continue
                b, lines, vis, inv, st = info[n]
                A = b['nb'] * (1 << b['depth'])
                t = p[n] * A if n in p else (-A if b['nb'] > 0 else 0)
                tot += t
                if t: terms.append('b%d:%+d(%s%s)' % (n, t, st, '' if not inv else ',inv%d' % len(inv)))
            print('%s pass-1 model %d  = %s' % (k, tot, ' '.join(terms)))


if __name__ == '__main__':
    main()
