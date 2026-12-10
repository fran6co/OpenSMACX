#!/usr/bin/env python3
"""constpiece.py: where a re-split ends a constant's piece, and which single input would end it elsewhere
(gt2 r105, 2026-12-10; built on sk's visitset.py, BACKEND 75.4 / 88 / 104.16).

    uv run python constpiece.py collect UNIT 0xADDR --src ALT.cpp --lane L --cache OUT.pkl
        trace one function with the marker/region hooks (reginverse.trace) and keep only resplit.collect's result
        (the raw log is deleted)
    uv run python constpiece.py pieces CACHE TC SYM [--web 'const 0']
        every traced re-split whose visit set holds a web matching --web: the trigger, the web's blocks, and the
        region markers the partition put on them (the predicted piece endpoints), checked by the replay
    uv run python constpiece.py want CACHE TC SYM --pass K --want end:B|start:B [--web 'const 0'] [--all]
        the inverse of visitset's --cut: single input changes that ADD the wanted marker (a piece the image ends
        there and ours does not). Levers, each replayed alone with passmodel.region_rule / region_markers:
          piece P not held     P's register out of its blocks (P served later / elsewhere / not at all)
          reg R held at bB     a register held in block B (a value live in R across B: a new or longer piece)
          web W not starved    W out of the visit set (its blocks not visited)
          edge block X -> Y    an earlier cut's edge reload on that edge
          held as of serve j   the trigger earlier

TC is the tracecorpus directory of the same source, SYM the decorated name (or a unique part of it)."""
import sys, os, argparse, collections, pickle
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import passmodel  # noqa: E402
import visitset as VS  # noqa: E402


def cmd_collect(a):
    import reginverse as RI
    import resplit
    os.environ['VC6TRACE_LANE'] = a.lane
    scratch = os.path.abspath(a.scratch or RI.default_scratch(a.lane))
    cwd = os.getcwd()
    os.chdir(RI.ROOT)
    _, work, tag, text, log = RI.trace(a.unit, a.addr, os.path.abspath(os.path.join(cwd, a.src)) if a.src else None, scratch)
    col = resplit.collect(log)
    pickle.dump(col, open(os.path.join(cwd, a.cache), 'wb'))
    if not a.keep:
        try: os.remove(log)
        except OSError: pass
    print('collect: %d weight passes, %d partitions -> %s' % (len(col[0]), len(passmodel.partitions(col)), a.cache))


def load(a):
    import deltasearch as DS
    col = pickle.load(open(a.cache, 'rb'))
    _, tr = DS.load_fn(a.tc, a.sym)
    return col, tr


def cmd_pieces(a):
    col, tr = load(a)
    parts = passmodel.partitions(col)
    for k, trig, steps in parts:
        try:
            P = VS.Part(col, tr, k)
        except SystemExit:
            continue
        webs = [lb for lb in P.visit if lb.startswith(a.web)]
        if not webs:
            continue
        reg0, mk0, dec0 = P.replay()
        traced = {(s, P.num.get(st['b'])) for st in P.steps for s in ()}  # placeholder: markers are replayed
        print('== pass index %d: trigger %s -> %s; visit set %d webs, %d blocks' % (k, trig, P.t.get('out'), len(P.visit), len(P.steps)))
        for w in webs:
            wb = P.web_blocks(w)
            on = {m for m in mk0 if m[1] in wb}
            print('  %-16s blocks %d (%s..%s)  markers %s' % (w, len(wb), min(wb) if wb else '-', max((b for b in wb if b < 65535), default='-'), VS.fmt_mk(on)))
        nreg = collections.Counter(reg0[st['b']] for st in P.steps)
        print('  regions: %s' % ' '.join('r%s:%d' % (r, n) for r, n in sorted(nreg.items(), key=lambda x: (x[0] is None, x[0] or 0))))


def cmd_want(a):
    col, tr = load(a)
    P = VS.Part(col, tr, a.k)
    want = (a.want.split(':')[0], int(a.want.split(':')[1]))
    wb = set()
    for lb in P.visit:
        if lb.startswith(a.web): wb |= P.web_blocks(lb)
    reg0, mk0, dec0 = P.replay()
    print('pass index %d: trigger %s -> %s; visit set %d webs, %d blocks; class %s' % (
        P.k, P.trig, P.t.get('out'), len(P.visit), len(P.steps), ' '.join(sorted(P.cls))))
    print('  visit set: %s' % ' '.join(P.visit))
    print('  replay %s marker %s; markers on %s blocks: %s' % ('HAS' if want in mk0 else 'lacks', a.want, a.web,
                                                              VS.fmt_mk({m for m in mk0 if m[1] in wb})))
    for st, d in dec0:
        if st['num'] in (want[1], want[1] + 1) or any(P.num.get(p) == want[1] for p in (st['preds'] or ())):
            print('  b%s %s held %s free %s; preds %s' % (
                st['num'], d, ' '.join(sorted(st['held'])), ' '.join(sorted(st['free'])),
                ' '.join('b%s(r%s)' % (P.num.get(p, '?'), reg0.get(p)) for p in (st['preds'] or ()))))
    rows = []

    def show(tag, mk):
        got = want in mk
        on0 = {m for m in mk0 if m[1] in wb}; on = {m for m in mk if m[1] in wb}
        rows.append((got, '%-46s %s  web markers -%s +%s' % (tag, 'ADDS   ' if got else 'no     ',
                                                               VS.fmt_mk(on0 - on) or '0', VS.fmt_mk(on - on0) or '0')))

    att, base = P.attribution()
    pieces = collections.OrderedDict()
    for b, rr in att.items():
        for r, lbs in rr.items():
            for lb in lbs: pieces.setdefault((lb, r), set()).add(b)
    for (lb, r), bl in pieces.items():
        if not any(P.num.get(st['b']) in bl for st in P.steps): continue
        def h(st, lb=lb, r=r, bl=bl):
            if st['num'] in bl and len(att[st['num']][r]) == 1 and r not in base.get(st['b'], ()): return st['held'] - {r}
            return st['held']
        _, mk, _ = P.replay(h)
        show('piece %s (%s) not held' % (lb, r), mk)
        # the same piece in another register (the image's colouring of an earlier piece)
        for r2 in sorted(P.cls - {r}):
            def h2(st, r=r, r2=r2, bl=bl):
                if st['num'] in bl and len(att[st['num']][r]) == 1 and r not in base.get(st['b'], ()):
                    return (st['held'] - {r}) | {r2}
                return st['held']
            _, mk, _ = P.replay(h2)
            if want in mk: show('piece %s in %s, not %s' % (lb, r2, r), mk)
    # a register held in one block (a value live there in that register: a longer or new piece / a fixed operand)
    for st in P.steps:
        if st['num'] == 65535: continue
        for r in sorted(P.cls - st['held']):
            def h(s, B=st['b'], r=r): return s['held'] | {r} if s['b'] == B else s['held']
            _, mk, _ = P.replay(h)
            if want in mk: show('reg %s held at b%d' % (r, st['num']), mk)
    allb = {lb: P.web_blocks(lb) for lb in P.visit}
    for lb in P.visit:
        keep = set().union(*[allb[x] for x in P.visit if x != lb] or [set()])
        _, mk, _ = P.replay(keep=keep)
        show('web %s not starved' % lb, mk)
    for st in P.steps:
        for X in (st['preds'] or ()):
            if X not in P.num or P.num[X] == 65535 or st['num'] == 65535: continue
            _, mk, _ = P.replay(edge=(X, st['b']))
            if want in mk: show('edge block on b%s -> b%s' % (P.num[X], st['num']), mk)
    ups = P.served_upto()
    held_at = collections.defaultdict(set)
    win = []; prev = None
    for n, (i, lb, r, bl) in enumerate(ups):
        if r in P.cls:
            for b in bl: held_at[b].add(r)
        def h(st):
            if st['num'] == 65535: return st['held']
            return base.get(st['b'], set()) | held_at[st['num']]
        _, mk, _ = P.replay(h)
        got = want in mk
        if got != prev: win.append((i, lb, got)); prev = got
    print('  held as of serve j: %s' % ', '.join('%s from serve %d (%s)' % ('marker' if g else 'none', i, lb) for i, lb, g in win))
    rows.sort(key=lambda g: not g[0])
    for g, line in (rows if a.all else rows[:a.show]):
        print('  ' + line)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    c = sp.add_parser('collect'); c.add_argument('unit'); c.add_argument('addr'); c.add_argument('--src')
    c.add_argument('--lane', default=os.environ.get('VC6TRACE_LANE')); c.add_argument('--scratch')
    c.add_argument('--cache', required=True); c.add_argument('--keep', action='store_true')
    for n in ('pieces', 'want'):
        p = sp.add_parser(n); p.add_argument('cache'); p.add_argument('tc'); p.add_argument('sym')
        p.add_argument('--web', default='const 0')
        if n == 'want':
            p.add_argument('--pass', dest='k', type=int, required=True); p.add_argument('--want', required=True)
            p.add_argument('--show', type=int, default=25); p.add_argument('--all', action='store_true')
    a = ap.parse_args()
    {'collect': cmd_collect, 'pieces': cmd_pieces, 'want': cmd_want}[a.cmd](a)


if __name__ == '__main__':
    main()
