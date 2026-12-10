#!/usr/bin/env python3
"""constprio.py TRACE.pkl FUNC [--const LABELPREFIX] [--rivals L1,L2] [--pass Q] [--levers]

Constant-web priority, read from a tracecorpus pickle (gt2 r105, 2026-12-10).  Priority uses BACKEND 3.2's
arithmetic, as inverse.Fn.prio_all computes it from the traced block records:

  priority(c) = sum over blocks b of c's weight pass:  n_b * f_b * w_c(b)   if c is referenced in b
                                                      - n_b * f_b           if c is only live through b
  n_b = candidates referenced in b (+ busy physical registers), f_b = 2^loop depth.

For a constant the per-reference cost w is 1 for a use against memory (store `mov [m],K`, `cmp [m],K` with K != 0,
`add [m],K`), and 0 for a compare with 0, a pushed argument, a use against a register and a free copy (`x = 0`
into a candidate).  So a zero compare buys no priority, but it makes the block "referenced", which removes that
block's live-through penalty and raises n_b for every candidate referenced there.  A constant pays the full
live-through charge with half a variable's credit per use, so a long zero web is strongly negative and is
decided late (after the re-split), unless its stores sit in crowded blocks.

Prints, per weight pass, every constant web's priority as (+credit, -through) with the per-block terms, the rank of
each constant against its rivals, and with --levers the gain of each single source lever on the constant:
  store@b   one more memory store of the constant in b (+n_b f_b, plus f_b per other referenced candidate,
            minus f_b per candidate live through b, since n_b grows)
  cmp0@b    a zero compare in through-block b (the -n_b f_b charge goes, n_b grows by one)
  cut@b     the web no longer spans b (+n_b f_b)
"""
import sys, os, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import inverse


def terms(F, q, lab):
    out = []
    for b in F.passes[q]:
        n = (len(b['R']) + b['extra']) * b['f']
        if lab in b['R']:
            out.append((b['num'], '+', n, b['R'][lab]))
        elif lab in b['L']:
            out.append((b['num'], '-', n, 0))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pkl')
    ap.add_argument('func')
    ap.add_argument('--const', default='const ')
    ap.add_argument('--rivals', default='')
    ap.add_argument('--pass', dest='q', type=int)
    ap.add_argument('--levers', action='store_true')
    ap.add_argument('--top', type=int, default=8)
    a = ap.parse_args()
    d = pickle.load(open(a.pkl, 'rb'))
    ks = [k for k in d if a.func in k]
    if not ks:
        sys.exit('no function matching %s' % a.func)
    tr = d[ks[0]]
    F = inverse.Fn(tr)
    P = F.base_prio
    served = collections.defaultdict(list)
    for s in F.S:
        served[s['label']].append((s['npass'], s['reg'], s['prio'], s['benefit']))
    rivals = [r for r in a.rivals.split(',') if r]
    for q in sorted(F.passes):
        if a.q is not None and q != a.q:
            continue
        labs = {l for b in F.passes[q] for l in list(b['R']) + list(b['L'])}
        ranked = sorted(labs, key=lambda l: -P[(q, l)])
        cs = [l for l in ranked if l.startswith(a.const)]
        if not cs:
            continue
        print('== weight pass %d: %d webs' % (q, len(ranked)))
        for l in cs + [r for r in rivals if r in labs]:
            t = terms(F, q, l)
            pos = sum(n * w for _, s, n, w in t if s == '+')
            neg = sum(n for _, s, n, w in t if s == '-')
            nref = sum(1 for x in t if x[1] == '+')
            print('  %-16s prio %5d = +%d -%d  rank %d/%d  blocks %d ref %d thru  served %s' % (
                l, P[(q, l)], pos, neg, ranked.index(l) + 1, len(ranked), nref, len(t) - nref, served.get(l, '-')))
            if a.levers and l.startswith(a.const):
                lv = []
                for b in F.passes[q]:
                    f = b['f']
                    n = (len(b['R']) + b['extra']) * f
                    if l in b['R']:
                        lv.append((n, 'store@%d' % b['num']))
                    elif l in b['L']:
                        lv.append((n, 'cmp0@%d' % b['num']))
                        lv.append((n, 'cut@%d' % b['num']))
                lv.sort(reverse=True)
                print('    levers (gain to %s): %s' % (l, ' '.join('%s:+%d' % (k, g) for g, k in lv[:a.top])))
                above = [r for r in ranked[:ranked.index(l)] if not r.startswith(a.const)]
                if above:
                    print('    nearest non-constant above: %s' % ' '.join(
                        '%s:%d' % (r, P[(q, r)]) for r in above[-4:]))


if __name__ == '__main__':
    main()
