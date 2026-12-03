#!/usr/bin/env python3
"""passmodel.py: whole-function allocator replay with weight passes (w1 r93; BACKEND 76).

Built on inverse.Fn (tracecorpus inputs). Step 1 (this file): the traced worklists, with the neighbour terms of
the pick limited to candidates that exist when the piece is served. A piece made by a re-split exists from the
first weight pass whose block states carry it; a neighbour created later (a re-split piece of a web that is still
whole at this pass) does not score. Step 2 (pass ends, carry-over, re-split cuts) builds on it.

    passmodel.py replay TRACE_DIR [--only SYM,..] [--show N]   reproduce our own registers
    passmodel.py regions TRACE.pkl SYM LOG                         region partitions (BACKEND 75.4) replayed from
                                                                   modelled held sets (step 2a, w1 r94)

Interface (stable; other vc6alloc modules build on it): served_pieces(tr, **edits) -> list in serving order of
    dict(i, label, name, kind, id, epoch, npass, prio, key, benefit, refs, mblocks, mrecs, split, traced, reg, fate)
  i       index into tr['served'] (tracecorpus order)
  label   'name#id' (hex id); id = the candidate number [cand+0x1c] as an int. Ids are recycled across re-splits:
          key a piece on (id, epoch); epoch = the re-split count before its worklist = npass - 1 (one re-split ends
          every pass). Ids differ between compiles, names do not
  kind    var / tmp / local / const / param / sym
  npass   the worklist (serving pass) it was served in; split = True for the pass's re-split trigger (always the
          last serve of its pass, BACKEND 87)
  prio, key, benefit, refs as traced (edits shift them); mblocks: block numbers its register is busy in
  traced  the traced register or None; reg = the replay's register, None = not served (memory), 'temp' = gone
  fate    the register, or 'memory' (served slot in the replay but no register), 'gone' (an edit removed it), or the
          trace's outcome for an unserved piece: 'skip' (benefit <= 0), 'nolive', 'deferred'
  mblocks block numbers its register is busy in; mrecs the same as block records (needs a tracecorpus trace
          from w1 r94 on: the pseudo blocks numbered 65535 are several records)
memory_symbols(tr) -> {name: dict(kind, served, pieces [dict(label, id, epoch, fate, reg, mblocks, mrecs)],
    walk [(name, size, kind)], slots [(offset, group, name, size)])}; a temporary's spill home sym<hex> is filed under tmp<hex>.
    passmodel.py dump TRACE.pkl SYM [--what pieces|memory] prints either as JSON.
edits: dprio / dkey / dben / dpass {i: delta or new pass}, gone (indices). TRACE pickles come from tracecorpus.py.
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


def served_pieces(tr, **edits):
    F = PFn(tr)
    reg, order, _ = F.simulate(trace=True, **edits)
    out = []; seen = set()
    for i in order:
        if i in seen: continue
        seen.add(i); s = F.S[i]
        r = reg.get(i)
        out.append(dict(i=i, label=s['label'], name=s['name'], kind=s['kind'], id=s['num'], epoch=s['npass'] - 1,
                        npass=s['npass'], prio=s['prio'], key=s['key'], benefit=s['benefit'], refs=s['refs'],
                        mblocks=list(s['mblocks']), mrecs=list(s.get('mrecs', ())), split=s['split'],
                        traced=s['reg'], reg=r, fate=r if r in ORDER else ('gone' if r == 'temp' else s['out'] if not s['reg'] else 'memory')))
    return out


def memory_symbols(tr, pieces=None):
    """per candidate name (named local, parameter, temporary, constant): its pieces in serving order, each
    dict(label, id, epoch, fate, reg, mblocks, mrecs), and the frame homes the trace's packing walk gives that
    name (walk: (name, size, kind); slots: (offset, group, name, size)). A temporary's spill home `sym<hex>` is
    filed under `tmp<hex>`; homes with no candidate (other sym<n>, named locals never weighted) get their own entry
    with kind 'home'. The trace carries no stack.c symbol index: join with slotmodel.trace by name."""
    pieces = pieces if pieces is not None else served_pieces(tr)
    out = collections.OrderedDict()
    for p in pieces:
        d = out.setdefault(p['name'], dict(kind=p['kind'], pieces=[], walk=[], slots=[]))
        d['pieces'].append({k: p[k] for k in ('label', 'id', 'epoch', 'fate', 'reg', 'mblocks', 'mrecs')})
    def home_key(nm):
        # a temporary's spill home is named after it: sym<hex> <-> tmp<hex> (spot_all: syme61 / tmpe61)
        if nm in out: return nm
        if nm.startswith('sym') and 'tmp' + nm[3:] in out: return 'tmp' + nm[3:]
        return nm
    for w in tr.get('walk', ()):
        out.setdefault(home_key(w[0]), dict(kind='home', pieces=[], walk=[], slots=[]))['walk'].append(w)
    for sl in tr.get('slots', ()):
        out.setdefault(home_key(sl[2]), dict(kind='home', pieces=[], walk=[], slots=[]))['slots'].append(sl)
    for d in out.values():
        d['served'] = any(p['fate'] in ORDER for p in d['pieces'])
    return out


# ------------------------------------------------------------------ step 2a: the region partition (BACKEND 75.4, 88)
def partitions(log):
    """the traced region partitions of a resplit.py log (vc6trace with REGION_HOOKS): list of (pass index,
    trigger label, steps); a step per visited block in visit order: dict(b = block record, num, held, xs = the
    predecessor regions tried, as (pred record, region held), dec = ('gj'|'gn', region) or None)"""
    import resplit
    _, served = resplit.collect(log)
    out = []
    for k, sv in enumerate(served):
        for t in sv:
            for P in t.get('parts', ()):
                if not P['ev']: continue
                steps = []; cur = None
                for e in P['ev']:
                    if e[0] == 'f': cur = dict(b=e[4], num=e[1], held=set(e[2]), free=set(e[3]), xs=[], preds=e[5] if len(e) > 5 else None); steps.append(cur)
                    elif e[0] == 'x' and cur is not None: cur['xs'].append((e[6], set(e[2])))
                    elif e[0] in ('gj', 'gn') and cur is not None: cur['dec'] = (e[0], e[2])
                out.append((k, t['name'], steps))
    return out


def pred_order(parts):
    """each block's predecessor edge order, merged from the tried sequences (each a prefix-ordered subsequence)"""
    seqs = collections.defaultdict(list)
    for _, _, steps in parts:
        for st in steps:
            seqs[st['b']].append([p for p, _ in st['xs']])
    preds = {}
    for b, ss in seqs.items():
        before = collections.defaultdict(set); nodes = []
        for sq in ss:
            for i, x in enumerate(sq):
                if x not in nodes: nodes.append(x)
                for y in sq[i + 1:]: before[y].add(x)
        out = []
        while nodes:
            x = next((n for n in nodes if not (before[n] & set(nodes))), nodes[0]); out.append(x); nodes.remove(x)
        preds[b] = out
    return preds


def region_rule(steps, cls, held_of, preds):
    """0x107251e5: blocks in visit order; a block with no free register gets no region; otherwise it joins the
    first predecessor region (edge order) whose held set lacks one of its free registers, else opens a new
    region. A region's held set is the union of its blocks' held sets. -> [(step, decision)]"""
    reg = {}; rheld = collections.defaultdict(set); n = 0; out = []
    for st in steps:
        held = held_of(st) & cls; free = cls - held
        if not free:
            out.append((st, None)); continue
        j = None
        for p in (st['preds'] if st.get('preds') is not None else preds.get(st['b'], ())):
            r = reg.get(p)
            if r and free - rheld[r]:
                j = r; break
        d = ('gj', j) if j else ('gn', n + 1)
        if not j: n += 1; j = n
        reg[st['b']] = j; rheld[j] |= held
        out.append((st, d))
    return out


def held_model(tr, parts):
    """held set of a block at a partition = a per-block base (calls and fixed registers: read once from the
    first traced partition of that class) plus the registers of the pieces served up to the trigger, from their
    mblocks. Pseudo blocks (65535) are several records with one number: their traced held set is kept."""
    S = tr['served']; pos = {}
    for i, s in enumerate(S): pos.setdefault(s['label'], i)
    base = {}
    def at(label, cls):
        h = collections.defaultdict(set)
        for j in range(pos[label] + 1):
            s = S[j]
            if s['reg']:
                for b in s['mblocks']: h[b].add(s['reg'])
        def held_of(st):
            if st['num'] == 65535: return st['held']
            k = (st['b'], frozenset(cls))
            if k not in base: base[k] = st['held'] - h[st['num']]
            return base[k] | h[st['num']]
        return held_of
    return at


def cmd_regions(a):
    tr = pickle.load(open(a.trace, 'rb'))[a.sym]
    parts = partitions(a.log); preds = pred_order(parts); hm = held_model(tr, parts)
    c = collections.Counter(); shown = 0
    for k, trig, steps in parts:
        cls = steps[0]['held'] | steps[0]['free']
        for mode, held_of in (('traced', lambda st: st['held']), ('model', hm(trig, cls))):
            tmap = {}; bad = None
            for st, d in region_rule(steps, cls, held_of, preds):
                td = st.get('dec')
                ok = (d is None and td is None) or (d and td and d[0] == td[0] and tmap.setdefault(td[1], d[1]) == d[1])
                c[mode + ('_ok' if ok else '_bad')] += 1
                if not ok and bad is None: bad = (st['num'], td, d)
            if bad and mode == 'model' and shown < a.show:
                shown += 1; print('  pass %d %s: first differing block b%d traced %s model %s' % ((k, trig) + bad))
    print('region decisions: traced held %s, modelled held %s' % (
        truth.pct(c['traced_ok'], c['traced_ok'] + c['traced_bad']), truth.pct(c['model_ok'], c['model_ok'] + c['model_bad'])))


def cmd_dump(a):
    import json
    tr = pickle.load(open(a.trace, 'rb'))[a.sym]
    out = dict(pieces=served_pieces(tr)) if a.what == 'pieces' else memory_symbols(tr)
    json.dump(out, sys.stdout, indent=1, default=str)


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
    d = sp.add_parser('dump'); d.add_argument('trace'); d.add_argument('sym'); d.add_argument('--what', choices=('pieces', 'memory'), default='pieces')
    g = sp.add_parser('regions'); g.add_argument('trace'); g.add_argument('sym'); g.add_argument('log'); g.add_argument('--show', type=int, default=8)
    a = ap.parse_args()
    if a.cmd == 'replay':
        cmd_replay(a)
    elif a.cmd == 'dump':
        cmd_dump(a)
    elif a.cmd == 'regions':
        cmd_regions(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
