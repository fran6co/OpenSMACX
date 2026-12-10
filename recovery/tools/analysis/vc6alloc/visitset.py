#!/usr/bin/env python3
"""visitset.py: why a re-split's region partition cuts a web at one block boundary (BACKEND 75.4, 88, 89).

    uv run python visitset.py LOG TC SYM --pass K --cut end:17 [--web _veh] [--show 20]
    uv run python visitset.py LOG TC SYM --check            (visit-set / partition replay over every re-split)

LOG is a vc6trace log with resplit.MARKER_HOOKS (reginverse.py --resplit leaves one), TC the tracecorpus directory of
the same source, SYM the decorated name. K is the pass index of the re-split (the `== pass K` index of
passmodel.partitions, i.e. resplit's `weight pass K+1`). --cut names a region marker the image lacks: `end:B` (a
marker at the end of block B) or `start:B`.

The partition (0x107251e5) is a function of three inputs, and the tool varies each one alone and replays the region
rule (passmodel.region_rule) and the marker step (passmodel.region_markers) on the traced partition:

  visit set   the starved webs of the trigger (resplit `gd`: displaced webs left with no register). The partition
              visits the union of their blocks. Removing one web from the set removes the blocks only it covers.
  held sets   per block, the base (calls, fixed registers) plus the register of every piece served up to the
              trigger in its mblocks. Each held (block, register) is attributed to its served piece; a lever is a
              piece whose register, taken out of all its blocks (the piece served later, elsewhere or not at all),
              removes the cut; or a base register freed in one block.
  edge blocks an earlier re-split's edge reload puts a pseudo block on a critical edge X -> Y (BACKEND 90, 100);
              it is visited just before Y, first in Y's predecessor list, so it can decide Y's region. Each
              visited edge gets one in turn. (The edge order itself is fixed by the flow graph, BACKEND 88.)
  timing      the same visit set partitioned with the held sets as of each earlier serve (the trigger earlier).

For each lever it prints whether the --cut marker goes and which other markers on the --web's blocks change (a
lever that moves the cut to the next boundary is not a fix). The levers name the source facts to change: the piece's
web (a use, a count, a web that exists or does not), the base register's statement (a call, a fixed operand)."""
# --cache keeps the resplit.collect result (the vc6trace log is 50-500 MB; LOG is then not read).
import sys, os, argparse, collections, pickle
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import passmodel  # noqa: E402
import resplit  # noqa: E402


def load(log, cache=None):
    if cache and os.path.isfile(cache):
        return pickle.load(open(cache, 'rb'))
    col = resplit.collect(log)
    if cache: pickle.dump(col, open(cache, 'wb'))
    return col


class Part:
    """one traced partition with its inputs: steps (visit order), trigger, visit set and the served pieces"""

    def __init__(self, col, tr, k):
        self.col = col; self.tr = tr; self.k = k
        parts = passmodel.partitions(col)
        hit = [p for p in parts if p[0] == k]
        if not hit: sys.exit('visitset: no traced partition at pass index %d (have %s)' % (k, sorted({p[0] for p in parts})))
        self.k, self.trig, self.steps = hit[0]
        self.all_parts = parts
        self.preds = passmodel.pred_order(parts)
        self.cls = self.steps[0]['held'] | self.steps[0]['free']
        t = next(t for t in col[1][k] if t['name'] == self.trig)
        self.t = t
        self.visit = [lb for lb, starved, left in t.get('displaced', []) if starved]
        self.left = {lb: left for lb, starved, left in t.get('displaced', [])}
        self.passes = col[0]
        self.num = {st['b']: st['num'] for st in self.steps}

    # -- inputs
    def web_blocks(self, lb):
        # a web is weighed in the pass that made it (and again when re-weighed): its latest record up to the trigger
        d = next((self.passes[q][lb] for q in range(self.k, -1, -1) if lb in self.passes[q]), None)
        if not d: return set()
        return set(d['live']) | {b for b, _, _ in d['refs']}

    def served_upto(self):
        """served pieces up to and including the trigger, in serving order: [(index, label, reg, mblocks)]"""
        S = self.tr['served']
        out = []
        for i, s in enumerate(S):
            if s['reg'] and s.get('mblocks'):
                out.append((i, s['label'], s['reg'], set(_ints(s['mblocks']))))
            if s['label'] == self.trig and int(s['npass']) == self.k + 1:
                break
        return out

    def attribution(self):
        """{block number: {reg: [piece labels]}} and the base {block number: set} (traced held minus the pieces)"""
        att = collections.defaultdict(lambda: collections.defaultdict(list))
        for i, lb, r, bl in self.served_upto():
            if r not in self.cls: continue
            for b in bl: att[b][r].append(lb)
        base = {}
        for st in self.steps:
            if st['num'] == 65535: continue
            base[st['b']] = st['held'] - set(att[st['num']])
        return att, base

    # -- the replay
    def replay(self, held_of=None, keep=None, edge=None):
        """region_rule + region_markers on the traced steps (restricted to blocks in keep when given) -> (reg map by
        record, markers by (side, number), decisions agreeing with the trace when unchanged). edge = (X, Y) records:
        an edge block on X -> Y (a pseudo block an earlier re-split's edge reload makes, BACKEND 100): visited just
        before Y, its only predecessor X, held = held(X) & held(Y), and first in Y's predecessor list"""
        steps = [st for st in self.steps if keep is None or st['num'] == 65535 or st['num'] in keep]
        held_of = held_of or (lambda st: st['held'])
        if edge:
            X, Y = edge
            sx = next(st for st in steps if st['b'] == X); sy = next(st for st in steps if st['b'] == Y)
            hx, hy = held_of(sx), held_of(sy)
            E = dict(b=('edge', X, Y), num=65535, held=hx & hy, free=self.cls - (hx & hy), preds=[X], xs=[])
            ys = dict(sy); ys['preds'] = [E['b']] + [p for p in (sy['preds'] or self.preds.get(Y, ())) if p != X]
            out = []
            for st in steps:
                if st is sy: out += [E, ys]
                else: out.append(st)
            steps = out
            h0 = held_of
            held_of = lambda st: st['held'] if st is E else h0(sy if st is ys else st)
        dec = passmodel.region_rule(steps, self.cls, held_of, self.preds)
        reg = {}; bare = []
        for st, d in dec:
            if d is None: bare.append(st['b']); reg[st['b']] = None
            else: reg[st['b']] = d[1]
        rp = {}
        for st in steps:
            ps = st['preds'] if st.get('preds') is not None else self.preds.get(st['b'], ())
            rp[st['b']] = list(ps)
        mk = passmodel.region_markers(reg, rp, bare)
        num = self.num
        mks = {(s, num.get(b, '?')) for s, b in mk}
        return reg, mks, dec


def _ints(x):
    if isinstance(x, str):
        import ast
        x = ast.literal_eval(x)
    return [int(v) for v in x]


def fmt_mk(ms):
    return ' '.join('%s:%s' % m for m in sorted(ms, key=lambda m: (m[1] if isinstance(m[1], int) else 1 << 20, m[0])))


def cmd_why(a, P):
    want = (a.cut.split(':')[0], int(a.cut.split(':')[1]))
    wb = set()
    for lb in P.visit:
        if a.web and lb.startswith(a.web): wb |= P.web_blocks(lb)
    reg0, mk0, dec0 = P.replay()
    print('pass index %d: trigger %s -> %s; visit set %d webs, %d blocks visited; class %s' % (
        P.k, P.trig, P.t.get('out'), len(P.visit), len(P.steps), ' '.join(sorted(P.cls))))
    print('  visit set: %s' % ' '.join(P.visit))
    print('  traced-held replay: %s marker %s' % ('has' if want in mk0 else 'LACKS', a.cut))
    if wb:
        on = {m for m in mk0 if m[1] in wb}
        print('  markers on %s blocks: %s' % (a.web, fmt_mk(on)))
    att, base = P.attribution()
    # the cut's own block decisions
    for st, d in dec0:
        if st['num'] == want[1] or any(P.num.get(p) == want[1] for p in (st['preds'] or ())):
            ps = st['preds'] or ()
            print('  b%s %s held %s free %s; preds %s' % (
                st['num'], d, ' '.join(sorted(st['held'])), ' '.join(sorted(st['free'])),
                ' '.join('b%s(r%s)' % (P.num.get(p, '?'), reg0.get(p)) for p in ps)))
    def show(tag, reg, mk):
        gone = want not in mk
        if a.web:
            on0 = {m for m in mk0 if m[1] in wb}; on = {m for m in mk if m[1] in wb}
            extra = 'web markers -%s +%s' % (fmt_mk(on0 - on) or '0', fmt_mk(on - on0) or '0')
        else: extra = ''
        return gone, '%-48s %s  %s' % (tag, 'REMOVES' if gone else 'keeps  ', extra)
    rows = []
    # (1) held: each served piece's register out of all its blocks
    pieces = collections.OrderedDict()
    for b, rr in att.items():
        for r, lbs in rr.items():
            for lb in lbs: pieces.setdefault((lb, r), set()).add(b)
    for (lb, r), bl in pieces.items():
        if not any(P.num.get(st['b']) in bl for st in P.steps): continue
        def h(st, lb=lb, r=r, bl=bl):
            if st['num'] in bl and len(att[st['num']][r]) == 1 and r not in base.get(st['b'], ()): return st['held'] - {r}
            return st['held']
        reg, mk, _ = P.replay(h)
        rows.append(show('piece %s (%s) not held' % (lb, r), reg, mk))
    # (2) base registers, one block at a time
    for st in P.steps:
        if st['num'] == 65535: continue
        for r in sorted(base.get(st['b'], ())):
            def h(s, B=st['b'], r=r): return s['held'] - {r} if s['b'] == B else s['held']
            reg, mk, _ = P.replay(h)
            g = show('base %s free at b%d' % (r, st['num']), reg, mk)
            if g[0]: rows.append(g)
    # (3) the visit set: one web out
    allb = {lb: P.web_blocks(lb) for lb in P.visit}
    for lb in P.visit:
        keep = set().union(*[allb[x] for x in P.visit if x != lb] or [set()])
        reg, mk, _ = P.replay(keep=keep)
        rows.append(show('web %s not starved (-%d blocks)' % (lb, len({st['num'] for st in P.steps} - keep - {65535})), reg, mk))
    # (5) an edge block on one visited edge X -> Y (an earlier cut's edge reload; pseudo block)
    for st in P.steps:
        for X in (st['preds'] or ()):
            if X not in P.num or P.num[X] == 65535 or st['num'] == 65535: continue
            reg, mk, _ = P.replay(edge=(X, st['b']))
            g = show('edge block on b%s -> b%s' % (P.num[X], st['num']), reg, mk)
            if g[0]: rows.append(g)
    # (4) the trigger earlier: the same visit set partitioned with the held sets as of serve j (the pieces served
    # after j not yet held). The serve windows where the cut goes say which serve the image's starve must precede.
    ups = P.served_upto()
    held_at = collections.defaultdict(set)
    win = []; prev = None
    for n, (i, lb, r, bl) in enumerate(ups):
        if r in P.cls:
            for b in bl: held_at[b].add(r)
        def h(st, n=n):
            if st['num'] == 65535: return st['held']
            return base.get(st['b'], set()) | held_at[st['num']]
        _, mk, _ = P.replay(h)
        gone = want not in mk
        if gone != prev: win.append((i, lb, gone)); prev = gone
    print('  held as of serve j (same visit set): %s' % ', '.join(
        '%s from serve %d (%s)' % ('cut gone' if g else 'cut', i, lb) for i, lb, g in win))
    rows.sort(key=lambda g: not g[0])
    for g, line in rows[:a.show] if not a.all else rows:
        print('  ' + line)


def cmd_check(a, col, tr):
    parts = passmodel.partitions(col)
    preds = passmodel.pred_order(parts)
    serves, cls = passmodel.conflicts(col)
    ok = bad = 0
    for k, trig, steps in parts:
        t = next((t for t in col[1][k] if t['name'] == trig), None)
        traced = sorted(lb for lb, st, _ in t.get('displaced', []) if st) if t else []
        model = passmodel.visit_set(serves, cls, k)
        same = set(traced) == set(model)
        ok += same; bad += not same
        if not same:
            print('pass %d %s: traced %d model %d; only traced %s; only model %s' % (
                k, trig, len(traced), len(model), sorted(set(traced) - set(model))[:8], sorted(set(model) - set(traced))[:8]))
    print('visit sets: %d/%d agree' % (ok, ok + bad))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('log'); ap.add_argument('tc'); ap.add_argument('sym')
    ap.add_argument('--pass', dest='k', type=int)
    ap.add_argument('--cut', default=None)
    ap.add_argument('--web', default=None)
    ap.add_argument('--show', type=int, default=25)
    ap.add_argument('--all', action='store_true')
    ap.add_argument('--cache', default=None, help='pickle the resplit.collect result here (and reuse it)')
    ap.add_argument('--check', action='store_true')
    a = ap.parse_args()
    import deltasearch as DS
    col = load(a.log, a.cache)
    _, tr = DS.load_fn(a.tc, a.sym)
    if a.check: return cmd_check(a, col, tr)
    P = Part(col, tr, a.k)
    cmd_why(a, P)


if __name__ == '__main__':
    main()
