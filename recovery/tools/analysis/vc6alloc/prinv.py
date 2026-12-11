#!/usr/bin/env python3
"""prinv.py: priority inverse for one serve-order fact (sv r1, 2026-12-06; BACKEND §63/§100.12/§104 rules).

    prinv.py PKL FUNC A [B ...] [--after] [--combos 2] [--show 30] [--blocks] [--replay] [--line-offset N]

PKL   tracecorpus pickle (vc6alloc/tracecorpus.py); FUNC a substring of the decorated name.
A     the piece that must be served first (label `name#id`, or a name prefix: the first served piece that matches).
B     competitors A must be served before (same pass). With --after, A must be served after every B instead.

Model (per piece, its own weight pass: the latest weight pass at or before its worklist that carries it; a
whole web keeps its pass-1 priority until a re-split re-weighs it): priority(X) = sum over blocks b of that pass
    referenced:   n_b * f_b * cost_X(b)     (cost = sum of reference weights: use/compare/inc 2, const 0/1,
                                             direct def 2, copy def 0)
    live through: - n_b * f_b               (X live through b, not referenced, some candidate referenced in b)
f_b = 2^depth. Order: priority desc, then larger tie key. The sum is checked against the traced priority.

Levers per block b (each prints its delta on A and every B, and whether A then wins):
    +cand   one more distinct candidate referenced in b (code-free named local, narrow intermediate, a constant
            used twice): every referenced X gains f*cost_X(b), every live-through X loses f
    -cand:Y one candidate fewer in b (Y no longer referenced there: inline a named local, drop a stand-in,
            a constant no longer a candidate): the reverse, Y itself loses its block term
    +ref:X  one more weight-2 reference of X in b (an extra use; for a live-through X the block also gains X
            in n_b)
    -ref:X  one reference of X fewer in b (X keeps at least one)
    kind:X  one of X's definitions in b switches direct (2) <-> copy (0) (`*=` vs `<<=`, `x = y op z` vs
            `x op= z`, BACKEND §100.38/§102.34)
    depth   X's references in b inside one more loop (doubles b's terms)
Combos of two levers are listed when no single lever suffices (--combos 2, default).

--replay scores each winning lever before any compile: every served piece weighed in a pass whose block the lever
touches is shifted by the lever's delta, and passmodel.PFn.simulate (step 1: traced passes, availability and
neighbour notes) replays the pick. An own copy preference is dropped when the lever moves the piece ahead of every
copy partner that was coloured before it (partner = a piece coloured in that register, sharing a block, not in
conflict): the preference only exists once the partner is coloured (BACKEND 101.7). Pass membership and re-split
pieces are the trace's (G1 is not modelled): a lever that moves a piece across a pass end is a screen only.
--line-offset adds N to the trace's line numbers (source line = trace line + N).
Checked: terraform 0x4D3470 (`dist` form) predicts dist eax / T ecx for every winning lever; the compiled
`level <= 2` probe (const 3 no longer a candidate in b171) gives exactly the predicted priorities (T 12, dist 12
key 5bf > 5bc, level 14) and the image's `add eax,-3` (BACKEND 108.x sv)."""
import sys, os, pickle, argparse, itertools, collections
VA = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, VA)

CONSTRUCT = {
    '+cand': 'one more distinct candidate referenced on these lines at no code: a narrow named intermediate '
             '(`const uint8_t b = e;`), a named copy of a global/member read that feeds a call or crosses one '
             '(soil_tech form), a constant used a second time (in a loop: once), a multi-use named local in '
             'place of a repeated read',
    '-cand': 'that candidate no longer referenced here: inline a named single-use local (it becomes a CSE or '
             'scratch temporary), drop a stand-in, read the value again instead of a named copy, a constant '
             'used only once',
    '+ref': 'one more weight-2 use of the piece on these lines (re-use the named value instead of re-reading '
            'memory; a use that CSE keeps)',
    '-ref': 'one use fewer (re-read memory instead of the named value; fold a use into an address)',
    'kind+': 'a copy definition (`x op= k`, `x <<= k`, `++x`, `x = x op y`) spelled as a direct one '
             '(`x *= 2^k`, `x = y op z`, `x = -x`): +2 per def (BACKEND 100.38, 102.34)',
    'kind-': 'a direct definition spelled as a copy form (`x <<= k` for `x *= 2^k`, `x op= y` for `x = x op y`)',
    'depth': 'the block one loop deeper (the reference moved into the loop body, or the loop around it)',
}

def load(pkl, func):
    d = pickle.load(open(pkl, 'rb'))
    ks = [k for k in d if func in k]
    if len(ks) != 1:
        sys.exit('function %r: %d matches %s' % (func, len(ks), ks[:5]))
    return ks[0], d[ks[0]]

def find(served, name):
    for s in served:
        if s['label'] == name:
            return s
    for s in served:
        if s['label'].startswith(name):
            return s
    sys.exit('no served piece %r' % name)


def find_any(f, name, P):
    """a served piece, or (em r58) a never-served piece named exactly: it is weighed in the latest weight pass
    <= P that references it (P = --pass, its birth worklist); key 0, priority = the model's."""
    for s in f['served']:
        if s['label'] == name or s['label'].startswith(name):
            return s
    if P and any(name in b['refs'] for b in f['blocks'] if b['npass'] <= P):
        return dict(label=name, prio=None, key=0, npass=P, reg='-', unserved=True)
    sys.exit('no served piece %r (an unserved piece needs its exact label and --pass)' % name)

PEN = (0x163, 0x164)


class Pass:
    def __init__(self, f, P):
        self.blocks = [b for b in f['blocks'] if b['npass'] == P]
        self.P = P
        self.ref = collections.defaultdict(dict)    # label -> {num: cost}
        self.thru = collections.defaultdict(set)    # label -> {num}
        self.nb = {}
        self.f = {}
        self.lines = {}
        self.cands = {}
        self.defs = collections.defaultdict(dict)   # label -> {num: (direct defs, copy defs)}
        for i, b in enumerate(self.blocks):
            # (em r59) the unnumbered blocks all carry num 65535: keyed by num they overwrote each other's n_b/f
            # and pooled their references, which mis-weighed every piece live through them (12 of 279 served
            # pieces off, up to 119). Each gets its own key past the numbered range.
            n = b['num'] if b['num'] != 65535 else 100000 + i
            self.nb[n] = b['nb']; self.f[n] = b['factor']
            self.cands[n] = {l for l, rs in b['refs'].items() if any(r[2] not in PEN for r in rs)}
            self.lines[n] = sorted({r[3] for rs in b['refs'].values() for r in rs if len(r) > 3 and r[3] is not None})
            for lab, rs in b['refs'].items():
                # the entry/exit load penalties (hooks pen163/pen164, opcodes 0x163/0x164) weigh the benefit only
                rs = [r for r in rs if r[2] not in PEN]
                if not rs:
                    continue
                self.ref[lab][n] = sum(r[0] for r in rs)
                self.defs[lab][n] = (sum(1 for r in rs if r[1] and r[0] == 2), sum(1 for r in rs if r[1] and r[0] == 0))
            for u in b.get('upd', ()):
                if u[1] == '-':
                    self.thru[u[0]].add(n)

    def prio(self, lab, ed=None):
        ed = ed or {}
        tot = 0
        for n in set(self.ref[lab]) | self.thru[lab]:
            nb = self.nb[n] + ed.get(('nb', n), 0); f = self.f[n] * ed.get(('f', n, lab), 1)
            if n in self.ref[lab]:
                c = self.ref[lab][n] + ed.get(('c', n, lab), 0)
                if c is None:
                    continue
                tot += nb * f * c
            else:
                tot -= nb * f
        return tot

    def parts(self, lab):
        out = []
        for n in sorted(set(self.ref[lab]) | self.thru[lab]):
            if n in self.ref[lab]:
                out.append((n, 'ref', self.nb[n], self.f[n], self.ref[lab][n], self.nb[n] * self.f[n] * self.ref[lab][n]))
            else:
                out.append((n, 'thru', self.nb[n], self.f[n], 0, -self.nb[n] * self.f[n]))
        return out


def deltas(PZ, labs, lever):
    """lever -> {lab: delta}; PZ: label -> Pass that weighs it"""
    kind, n, who = lever
    out = {}
    for x in labs:
        Pz = PZ[x]
        if n not in Pz.nb:
            out[x] = 0
            continue
        nb, f = Pz.nb[n], Pz.f[n]
        r = Pz.ref[x].get(n); t = n in Pz.thru[x]
        d = 0
        if kind == '+cand':
            d = f * r if r is not None else (-f if t else 0)
        elif kind == '-cand':
            if x == who:
                d = -nb * f * r
            else:
                d = -f * r if r is not None else (f if t else 0)
        elif kind == '+ref':
            if x == who:
                d = 2 * nb * f if r is not None else ((nb + 1) * 2 * f + (nb * f if t else 0))
            elif Pz.ref[who].get(n) is None:   # who enters n_b
                d = f * r if r is not None else (-f if t else 0)
        elif kind == '-ref':
            if x == who:
                d = -2 * nb * f
        elif kind == 'kind+':
            if x == who:
                d = 2 * nb * f
        elif kind == 'kind-':
            if x == who:
                d = -2 * nb * f
        elif kind == 'depth':
            d = nb * f * r if r is not None else (-nb * f if t else 0)
        out[x] = d
    return out


def levers(PZ, A, Bs):
    Pz = PZ[A]
    blocks = sorted(set(Pz.ref[A]) | Pz.thru[A] | {n for B in Bs for n in set(PZ[B].ref[B]) | PZ[B].thru[B]})
    for n in blocks:
        yield ('+cand', n, None)
        for y in sorted(Pz.cands.get(n, ())):
            if y not in (A,) + tuple(Bs):
                yield ('-cand', n, y)
        for x in (A,) + tuple(Bs):
            if n in PZ[x].ref[x] or n in PZ[x].thru[x]:
                yield ('+ref', n, x)
                if PZ[x].ref[x].get(n, 0) > 2:
                    yield ('-ref', n, x)
                dd, cd = PZ[x].defs[x].get(n, (0, 0))
                if cd:
                    yield ('kind+', n, x)
                if dd:
                    yield ('kind-', n, x)
        yield ('depth', n, None)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('pkl'); ap.add_argument('func'); ap.add_argument('A'); ap.add_argument('B', nargs='*')
    ap.add_argument('--pass', dest='P', type=int); ap.add_argument('--after', action='store_true')
    ap.add_argument('--at', type=int, help='compare the pieces as the queue holds them at worklist AT (each piece\'s '
                    'latest weight pass <= AT): for a piece born early with a negative priority against a web served '
                    'at AT')
    ap.add_argument('--combos', type=int, default=2); ap.add_argument('--show', type=int, default=30)
    ap.add_argument('--line-offset', type=int, default=0, help='add to the trace\'s line numbers (source file line - trace line)')
    ap.add_argument('--ranges', help='print each piece\'s priority summed per block range (LO-HI,LO-HI..)')
    ap.add_argument('--blocks', action='store_true', help='print each piece\'s per-block terms')
    ap.add_argument('--replay', action='store_true', help='replay each winning lever with passmodel (every '
                    'piece of the weighing passes shifted by the lever, not only A and B) and print the registers')
    a = ap.parse_args()
    name, f = load(a.pkl, a.func)
    sA = find_any(f, a.A, a.P); A = sA['label']
    sBs = [find_any(f, b, a.P) for b in a.B]; Bs = [s['label'] for s in sBs]
    P = a.P or sA['npass']
    passes = {}
    def pass_of(lab, np):
        ps = sorted({b['npass'] for b in f['blocks'] if b['npass'] <= np and (lab in b['refs'] or any(u[0] == lab for u in b.get('upd', ())))})
        q = ps[-1] if ps else np
        if q not in passes:
            passes[q] = Pass(f, q)
        return passes[q]
    at = a.at or 1 << 30
    PZ = {s['label']: pass_of(s['label'], min(s['npass'], at)) for s in [sA] + sBs}
    Pz = PZ[A]
    print('%s  served in pass %d' % (name, P))
    labs = [A] + Bs
    pr = {}
    for s in [sA] + sBs:
        Pz = PZ[s['label']]
        m = Pz.prio(s['label']); pr[s['label']] = m
        if s.get('unserved'):
            s['prio'] = m   # never served: no traced priority, the model's stands in
        print('  weighed in pass %d' % Pz.P, end='')
        print('  %-22s traced prio %5d key %4x pass %d reg %-5s | model %5d%s' % (
            s['label'], s['prio'], s['key'], s['npass'], s['reg'], m, '' if m == s['prio'] or Pz.P < s['npass'] and a.at else '  (MODEL DIFFERS)'))
        if a.ranges:
            # (em r58) the priority summed over block ranges, e.g. --ranges 4-34,35-62,63-136
            for rg in a.ranges.split(','):
                lo, hi = (int(x) for x in rg.split('-'))
                ps = [p for p in Pz.parts(s['label']) if lo <= p[0] <= hi]
                print('      b%d-%d  %+d  (%d referenced, %d live-through)' % (lo, hi, sum(p[5] for p in ps),
                      sum(1 for p in ps if p[1] == 'ref'), sum(1 for p in ps if p[1] == 'thru')))
        if a.blocks:
            for n, k, nb, fb, c, v in Pz.parts(s['label']):
                print('      b%-4d %-4s n_b %2d f %d cost %2d -> %+d   lines %s' % (n, k, nb, fb, c, v, [l + a.line_offset for l in Pz.lines[n][:6]]))
    key = {s['label']: s['key'] for s in [sA] + sBs}

    def wins(p):
        for B in Bs:
            first = (p[A], key[A]) > (p[B], key[B])
            if first == a.after:
                return False
        return True

    def gap(p):
        if a.after:
            return min((p[B] - p[A]) * 2 + (1 if key[B] > key[A] else 0) - 1 for B in Bs)
        return min((p[A] - p[B]) * 2 + (1 if key[A] > key[B] else 0) - 1 for B in Bs)

    print('  now: %s (gap %+d half-points; >= 0 wins)' % ('A wins' if wins(pr) else 'A loses', gap(pr)))
    Pz = PZ[A]
    L = list(levers(PZ, A, Bs))
    res = []
    for lv in L:
        d = deltas(PZ, labs, lv)
        p = {x: pr[x] + d[x] for x in labs}
        res.append((wins(p), gap(p), (lv,), d, p))
    good = [r for r in res if r[0]]
    def fmt(lvs):
        return ' + '.join('%s b%d%s' % (k, n, (':' + w) if w else '') for k, n, w in lvs)
    def show(rows):
        for w, g, lvs, d, p in rows[:a.show]:
            print('  %-4s gap %+4d  %-44s %s   lines %s' % ('WIN' if w else '', g, fmt(lvs),
                  ' '.join('%s%+d' % (x.split('#')[0][:10], d[x]) for x in labs),
                  ';'.join(str([l + a.line_offset for l in next((P.lines[n] for P in [PZ[x] for x in labs] if n in P.lines), [])][:4]) for _, n, _ in lvs)))
    allpz = {}
    def replay(lvs):
        import passmodel
        dp = {}
        for i, sv in enumerate(f['served']):
            lab = sv['label']
            if lab not in allpz:
                allpz[lab] = pass_of(lab, sv['npass'])
            d = sum(deltas({lab: allpz[lab]}, [lab], lv)[lab] for lv in lvs)
            if d:
                dp[i] = d
        F = passmodel.PFn(f)
        base, _, _ = F.simulate(trace=True)
        # an own copy preference exists only once its partner is coloured (LEARNINGS 2.1, BACKEND 101.7): a piece
        # the lever moves ahead of a neighbour it copies loses that preference. The trace does not name the partner:
        # drop the moved pieces' own preferences for registers held by a conflicting piece now served after them.
        neworder = sorted(range(len(F.S)), key=lambda i: (F.S[i]['npass'], -(F.S[i]['prio'] + dp.get(i, 0)), -F.S[i]['key'], i))
        oldorder = sorted(range(len(F.S)), key=lambda i: (F.S[i]['npass'], -F.S[i]['prio'], -F.S[i]['key'], i))
        pos_new = {i: k for k, i in enumerate(neworder)}; pos_old = {i: k for k, i in enumerate(oldorder)}
        saved = {}
        mb = [set(x['mblocks']) for x in F.S]
        for i in range(len(F.S)):
            own = F.S[i]['own']
            if not own or not F.S[i]['reg']: continue
            keep = {}
            for r, v in own.items():
                # copy partners: coloured r, sharing a block with i, not interfering with it
                partners = [j for j in range(len(F.S)) if j != i and base.get(j) == r and mb[j] & mb[i]
                            and j not in F.conf.get(i, ())]
                was_before = [j for j in partners if pos_old[j] < pos_old[i]]
                now_before = [j for j in was_before if pos_new[j] < pos_new[i]]
                if was_before and not now_before:
                    continue
                keep[r] = v
            if keep != own:
                saved[i] = own; F.S[i]['own'] = keep
        reg, order, _ = F.simulate(dprio=dp, trace=True)
        for i, own in saved.items():
            F.S[i]['own'] = own
        moved = [(F.S[i]['label'], base.get(i), reg.get(i)) for i in reg if reg.get(i) != base.get(i)]
        return {F.S[i]['label']: reg.get(i) for i in range(len(F.S))}, moved, len(dp)
    def show_replay(rows):
        for w, g, lvs, d, p in rows[:a.show]:
            rg, moved, nd = replay(lvs)
            print('       replay %-40s %s; %d pieces shifted, %d registers move: %s' % (fmt(lvs),
                  ' '.join('%s=%s' % (x, rg.get(x)) for x in labs), nd, len(moved),
                  ', '.join('%s %s->%s' % m for m in moved[:8])))
    print('single levers that win (%d of %d):' % (len(good), len(res)))
    show(sorted(good, key=lambda r: -r[1]))
    if a.replay:
        show_replay(sorted(good, key=lambda r: -r[1]))
    print('source constructs:')
    for k in sorted({lv[0] for r in good for lv in r[2]}):
        print('  %-6s %s' % (k, CONSTRUCT[k]))
    if not good:
        print('best single levers:')
        show(sorted(res, key=lambda r: -r[1])[:12])
        if a.combos >= 2:
            pos = [r for r in res if r[1] > gap(pr)]
            cm = []
            for r1, r2 in itertools.combinations(pos, 2):
                if r1[2][0][1:] == r2[2][0][1:] and r1[2][0][0] == r2[2][0][0]:
                    continue
                d = {x: r1[3][x] + r2[3][x] for x in labs}
                p = {x: pr[x] + d[x] for x in labs}
                cm.append((wins(p), gap(p), r1[2] + r2[2], d, p))
            cw = sorted([c for c in cm if c[0]], key=lambda r: -r[1])
            print('two-lever combos that win (%d):' % len(cw))
            show(cw)
            if a.replay:
                show_replay(cw)


if __name__ == '__main__':
    main()
