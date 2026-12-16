#!/usr/bin/env python3
"""regionhist.py: the region partition of each re-split, block by block (BACKEND 75.4 join rule), from a vc6trace log.

  regionhist.py build LOG OUT.pkl          parse the log once (resplit.collect + block numbers); the log can then go
  regionhist.py show OUT.pkl PASS B0 B1    re-split after weight pass PASS, blocks B0..B1: held/free registers, the
                                           predecessor list with each predecessor's region, every tried predecessor
                                           ([region union] | [free left]) and JOIN/NEW
  regionhist.py preds OUT.pkl BLOCK        the block's predecessor list and decision at every re-split that visits it
                                           (edge blocks, number 65535, print as E(their predecessors))
  regionhist.py served OUT.pkl PASS B0 B1  pieces served up to weight pass PASS with their register, live in B0..B1

LOG is what `reginverse.py UNIT ADDR [--src X.cpp] --resplit NAME` leaves in the lane's trace directory
(ri_<unit>_<addr>.log, about 1.3 GB for a large function: build the pickle, then delete it).
A block joins the first predecessor (list order) whose region leaves it a free register; the list is not static:
a join's jump edges are newest first with the fall-through last, and a re-split's new edge block goes to the front.
(ga1 2026-12-16, enemy_move b2152/b2216.)"""
import sys, os, pickle, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)


def rng(xs):
    xs = sorted(set(xs)); o = []; i = 0
    while i < len(xs):
        j = i
        while j + 1 < len(xs) and xs[j + 1] == xs[j] + 1: j += 1
        o.append('%d' % xs[i] if i == j else '%d-%d' % (xs[i], xs[j])); i = j + 1
    return ','.join(o)


def build(log, out):
    import resplit as R
    T = R.T; blk = {}; orig = T.parse

    def tee(l):
        for name, v in orig(l):
            if name == 'blk' and v[0] is not None and v[1] is not None: blk[v[0]] = v[1] & 0xffff
            yield name, v
    T.parse = tee
    try: passes, served = R.collect(log)
    except TypeError as e: sys.exit('regionhist: %s is incomplete (cut mid-record: %s); trace again with free disk space' % (log, e))
    finally: T.parse = orig
    pickle.dump(dict(passes=passes, served=served, blkno=blk), open(out, 'wb'))


def _trigger(served, p):
    t = [s for s in served[p - 1] if s.get('split')]
    return t[-1] if t else None


def show(d, p, b0, b1):
    served, blk = d['served'], d['blkno']; t = _trigger(served, p)
    if t is None: print('no re-split after weight pass %d' % p); return
    print('re-split after weight pass %d: %s -> %s' % (p, t['name'], t['out']))
    print('visit set:', ' '.join(lb for lb, e, *_ in t.get('displaced', ()) if e) or '- (no starved web: no partition)')
    for n, P in enumerate(t.get('parts', ()), 1):
        if not P['ev']: continue
        regof = {}; rheld = collections.defaultdict(set); held = {}
        print('partition %d (%d blocks visited)' % (n, P['visit']))
        for e in P['ev']:
            if e[0] == 'f':
                held[e[4]] = e
                if b0 <= e[1] <= b1 or e[1] == 65535 and any(b0 <= blk.get(x, -1) <= b1 for x in e[5]):
                    print('  b%-5d held {%s} free {%s} preds [%s]' % (e[1], ' '.join(e[2]), ' '.join(e[3]), ' '.join(
                        'b%d%s' % (blk.get(x, -1), ('(r%s)' % regof[x]) if x in regof else '(-)') for x in e[5])))
            elif e[0] == 'x':
                if b0 <= e[1] <= b1: print('      tried pred b%s: [%s] | [%s]' % (e[4], ' '.join(e[2]), ' '.join(e[3])))
            else:
                regof[e[3]] = e[2]
                if e[3] in held: rheld[e[2]] |= set(held[e[3]][2])
                if b0 <= e[1] <= b1:
                    print('      %s region %s (region held union now {%s})' % (
                        'JOIN' if e[0] == 'gj' else 'NEW ', e[2], ' '.join(sorted(rheld[e[2]]))))


def preds(d, B):
    served, blk = d['served'], d['blkno']; last = None
    for k, ss in enumerate(served):
        for s in ss:
            if not s.get('split'): continue
            for n, P in enumerate(s.get('parts', ()), 1):
                regof = {}; held = {}; pof = {}
                for e in P['ev']:
                    if e[0] == 'f': held[e[4]] = e; pof[e[4]] = e[5]
                    elif e[0] in ('gj', 'gn'):
                        regof[e[3]] = e[2]
                        if e[1] != B: continue
                        f = held.get(e[3])

                        def nm(x):
                            b = blk.get(x, -1)
                            if b != 65535: return 'b%d' % b
                            return 'E(%s)' % ','.join('b%d' % blk.get(y, -1) for y in pof.get(x, [])) if x in pof else 'E(?)'
                        pl = ' '.join('%s:%s' % (nm(x), ('r%s' % regof[x]) if x in regof else '-') for x in f[5]) if f else '?'
                        print('pass %3d %-22s -> %-3s part %d: b%d held {%s} free {%s} preds [%s] -> %s r%s' % (
                            k + 1, s['name'], s['out'], n, B, ' '.join(f[2]) if f else '?', ' '.join(f[3]) if f else '?',
                            pl if pl != last else '(same)', 'JOIN' if e[0] == 'gj' else 'NEW', e[2]))
                        last = pl


def served_in(d, p, b0, b1):
    served, passes = d['served'], d['passes']; seen = {}
    for kk in range(0, min(p, len(passes))):
        for lb, w in passes[kk].items(): seen[lb] = w
        for s in served[kk]:
            w = seen.get(s['name'])
            if w is None or s['out'] in ('?', 'unserved'): continue
            lv = [x for x in w['live'] if x is not None and b0 <= x <= b1]
            if lv:
                print('pass %3d %-26s -> %-4s refs %3d live here %-28s all %s %s' % (
                    kk + 1, s['name'], s['out'], len(w['refs']), rng(lv),
                    rng([x for x in w['live'] if x is not None and x < 65535])[:60], 'TRIGGER' if s.get('split') else ''))


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) == 3 and a[0] == 'build': build(a[1], a[2])
    elif len(a) == 5 and a[0] == 'show': show(pickle.load(open(a[1], 'rb')), int(a[2]), int(a[3]), int(a[4]))
    elif len(a) == 3 and a[0] == 'preds': preds(pickle.load(open(a[1], 'rb')), int(a[2]))
    elif len(a) == 5 and a[0] == 'served': served_in(pickle.load(open(a[1], 'rb')), int(a[2]), int(a[3]), int(a[4]))
    else: print(__doc__); sys.exit(2)
