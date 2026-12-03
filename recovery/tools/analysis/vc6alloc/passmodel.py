#!/usr/bin/env python3
"""passmodel.py: whole-function allocator replay with weight passes (w1 r93; BACKEND 76).

Built on inverse.Fn (tracecorpus inputs). Step 1 (this file): the traced worklists, with the neighbour terms of
the pick limited to candidates that exist when the piece is served. A piece made by a re-split exists from the
first weight pass whose block states carry it; a neighbour created later (a re-split piece of a web that is still
whole at this pass) does not score. Step 2 (pass ends, carry-over, re-split cuts) builds on it.

    passmodel.py replay TRACE_DIR [--only SYM,..] [--show N]   reproduce our own registers
"""
import sys, os, collections, argparse, pickle
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import inverse
import truth

ORDER = inverse.ORDER


class PFn(inverse.Fn):
    def __init__(self, tr):
        super().__init__(tr)
        first = {}
        for q, bl in self.passes.items():
            for b in bl:
                for l in list(b['R']) + list(b['L']):
                    if q < first.get(l, 1 << 30):
                        first[l] = q
        # a piece exists from the first weight pass that carries it (else from its own worklist)
        for s in self.S:   # a piece named in a serve's notes exists at that serve's pass
            for kind, who, r, v in s['nb']:
                if s['npass'] < first.get(who, 1 << 30):
                    first[who] = s['npass']
        self.born = [min(first.get(s['label'], s['npass']), s['npass']) for s in self.S]
        # a neighbour's preference note is a copy towards another candidate or a register; one towards a
        # candidate exists only once that candidate is decided. The trace records it from the first serve whose
        # notes carry it: count it only for pieces served after that (diplomacy_check tmp177#6c: tmpf68's edx
        # preference is its copy with tmp177 itself, first recorded at the next serve)
        self.pref_from = {}
        for k, s in enumerate(self.S):
            for kind, who, r, v in s['nb']:
                if kind == 'pref':
                    self.pref_from.setdefault((who, r), k)

    def exists(self, j, np_):
        return self.born[j] <= np_

    def simulate(self, dprio=None, dkey=None, dben=None, trace=False, dpass=None, gone=()):
        S = self.S
        dprio = dprio or {}; dkey = dkey or {}; dben = dben or {}; dpass = dpass or {}
        reg = {}; decided = set(); order_all = []; notes = []
        groups = collections.defaultdict(list)
        for i, s in enumerate(S):
            groups[dpass.get(i, s['npass'])].append(i)
        for np_, idx in sorted(groups.items()):
            idx = sorted(idx, key=lambda i: (-(S[i]['prio'] + dprio.get(i, 0)), -(S[i]['key'] + dkey.get(i, 0)), i))
            for i in idx:
                s = S[i]
                order_all.append(i)
                if i in decided:
                    continue
                if i in gone:
                    decided.add(i); reg[i] = 'temp'; continue
                if not s['reg']:
                    decided.add(i)
                    if s['benefit'] + dben.get(i, 0) > 0 and s['out'] == 'skip':
                        notes.append(('positive', i))
                    continue
                decided.add(i)
                if s['benefit'] + dben.get(i, 0) <= 0 and s['benefit'] > 0:
                    reg[i] = None; continue
                held = {reg[j] for j in self.conf[i] if j in decided and reg.get(j)}
                av = [r for r in ORDER if r in self.base[i] and r not in held]
                if not av:
                    reg[i] = None; continue
                sc = self.score(i, np_, decided, reg, dben)
                best = None
                for r in av:
                    if best is None or sc[r] < sc[best]:
                        best = r
                reg[i] = best
        if trace:
            return reg, order_all, notes
        return reg

    def score(self, i, np_, decided, reg, dben):
        S = self.S; s = S[i]
        sc = collections.Counter()
        seen = set()
        # this serve's own notes name the neighbour preferences the pick counted: a preference noted here counts
        # even where the inferred conflicts (whole-range mblocks of a later piece) would have taken the register
        # from the neighbour (diplomacy_check tmpf25#15e: tmp11b2's eax)
        noted = {(who, r) for kind, who, r, v in s['nb'] if kind == 'pref'}
        for j in self.conf[i]:
            if j in decided or S[j]['benefit'] + dben.get(j, 0) <= 0 or self.base[j] is None:
                continue
            if not self.exists(j, np_):
                continue
            seen.add(S[j]['label'])
            hj = {reg[x] for x in self.conf[j] if x in decided and reg.get(x)}
            avj = [r for r in ORDER if r in self.base[j] and r not in hj]
            for r, v in self.pref.get(S[j]['label'], {}).items():
                if (r in avj or (S[j]['label'], r) in noted) and self.pref_from.get((S[j]['label'], r), -1) <= i:
                    # (no neighbour note at all: the piece's own preference, a register one, counts throughout)
                    sc[r] += v
            if len(avj) == 1:
                sc[avj[0]] += 100 * (S[j]['benefit'] + dben.get(j, 0))
        new = None
        for kind, who, r, v in s['nb']:
            j = self.lab2i.get(who)
            if j is None or (self.base[j] is None and j not in decided):
                if new is None:
                    new = [x for x in decided if x > i and reg.get(x)]
                rn = self.label_range(who, self.q[i])
                if any(reg[x] == r and self.mb[x] & rn for x in new):
                    continue
                sc[r] += v * (100 if kind == 'one' else 1)
        for r, v in s['own'].items():
            sc[r] -= v
        return sc


def check(f):
    F = PFn(f); reg, order, _ = F.simulate(trace=True)
    S = f['served']; pos = {i: k for k, i in enumerate(order)}
    bad = sorted(((i, S[i]['label'], S[i]['npass'], S[i]['reg'], reg.get(i)) for i, s in enumerate(S)
                  if s['reg'] and reg.get(i) != s['reg']), key=lambda x: pos.get(x[0], 1 << 30))
    return F, sum(1 for s in S if s['reg']), bad


def cmd_replay(a):
    T = truth.load_trace(a.trace)
    only = set(a.only.split(',')) if a.only else None
    c = collections.Counter(); shown = 0
    for (unit, sym), f in T.items():
        if not f['served'] or (only and not any(o in sym for o in only)):
            continue
        F, n, bad = check(f)
        c['served'] += n; c['same'] += n - len(bad); c['fn'] += 1; c['fn_ok'] += not bad
        if bad and (only or shown < a.show):
            shown += 1
            print('  differs: %s %s (%d of %d): first %s' % (unit, sym, len(bad), n, bad[:4]))
    print('passmodel replay: registers %s, functions %s' % (truth.pct(c['same'], c['served']), truth.pct(c['fn_ok'], c['fn'])))


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    r = sp.add_parser('replay'); r.add_argument('trace'); r.add_argument('--only'); r.add_argument('--show', type=int, default=10)
    a = ap.parse_args()
    if a.cmd == 'replay':
        cmd_replay(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
