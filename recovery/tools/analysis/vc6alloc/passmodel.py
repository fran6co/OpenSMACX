#!/usr/bin/env python3
"""passmodel.py: whole-function allocator replay with weight passes (w1 r93; BACKEND 76).

Built on inverse.Fn (tracecorpus inputs). Step 1 (this file): the traced worklists, with the neighbour terms of
the pick limited to candidates that exist when the piece is served. A piece made by a re-split exists from the
first weight pass whose block states carry it; a neighbour created later (a re-split piece of a web that is still
whole at this pass) does not score. Step 2 (pass ends, carry-over, re-split cuts) builds on it.

    passmodel.py replay TRACE_DIR [--only SYM,..] [--show N]   reproduce our own registers
    passmodel.py regions TRACE.pkl SYM LOG                         region partitions (BACKEND 75.4) replayed from
                                                                   modelled held sets (step 2a, w1 r94)

    conflicts(LOG) / visit_set(...)                                exact conflict edges and the visit set
                                                                   (step 2b, w1 r96)
    visit_sets(starved, wflags) / visit_blocks(webs, blocks_of)    the commit's two visit sets and the blocks a
                                                                   partition visits (0x10725345; w1 r97, BACKEND 92)
    Live(log or collect(order=True))                               statement-level interference per weight pass
    source_edit / const_moves / edit_deltas                        a literal-only source edit -> block edits ->
                                                                   priority and benefit deltas (step 3, w1 r97)
    Predict(tr, collect, deltas).run(last_pass)                    replay to the first changed pass end, then step
                                                                   passes: pick, starve, cut, carry over (step 4)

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


# ------------------------------------------------------------------ step 2b: the visit set (BACKEND 91)
REG6 = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi')


def conflicts(log):
    """exact conflict edges from the commit 0x107169c9 (resplit `gd`, logged on every serve that has
    undecided neighbours): per serve dict(k = pass index, label, reg, split, webs = the undecided webs it
    displaced, left = {web: registers left}), and each web's initial register set (its first logged set
    plus the register that serve removed)"""
    import resplit
    served = (log[1] if isinstance(log, tuple) else resplit.collect(log)[1])   # a log path or a collect() result
    serves = []; cls = {}
    for k, sv in enumerate(served):
        for t in sv:
            reg = t['out'] if t['out'] in REG6 else None
            d = t.get('displaced', [])
            for lb, e, left in d:
                if lb not in cls: cls[lb] = set(left) | ({reg} if reg else set())
            serves.append(dict(k=k, label=t['name'], reg=reg, split=bool(t.get('split')),
                               webs=[lb for lb, _, _ in d], left={lb: set(l) for lb, _, l in d}, wflags=t.get('wflags', {})))
    return serves, cls


def visit_set(serves, cls, kstop, regof=lambda s: s['reg']):
    """the starved webs of pass kstop's trigger (its visit set, BACKEND 75.4) when every serve up to it takes
    regof(serve): a web's set loses the register of each serve that displaces it"""
    rem = {}
    for s in serves:
        if s['k'] > kstop: break
        r = regof(s)
        for w in s['webs']:
            rem.setdefault(w, set(cls[w])).discard(r)
        if s['split'] and s['k'] == kstop:
            return sorted(w for w in s['webs'] if not rem[w])
    return []


def visit_sets(starved, wflags):
    """the commit's two visit sets (0x107169c9, BACKEND 92): a starved web whose flag byte [web+5] has 0x80 and that
    is not a constant goes to the byte-register partition (class [0x107ac18c] = eax ecx edx ebx, run first); the
    other starved webs form the second partition, on the trigger's class. A set of fewer than 3 webs takes the
    per-web fallback instead of a region partition (0x10725205). -> (byte set, rest)"""
    A = [w for w in starved if wflags.get(w, (0, 0))[0] & 0x80 and wflags.get(w, (0, 0))[1] != 0xd]
    return A, [w for w in starved if w not in A]


def visit_blocks(webs, blocks_of):
    """0x10725345: a partition visits the blocks whose member set [block+0x48] meets its visit set, i.e. the union of
    the visit webs' blocks (blocks_of(web) -> block numbers); none under the 3-web fallback"""
    return set().union(*[blocks_of(w) for w in webs]) if len(webs) >= 3 else set()


class Live:
    """statement-level liveness of the webs of a resplit.collect(log, order=True) result, for interference where the
    log has no edge (a web the trace never served). A web's interval in a block is from the block start (live in) or
    its first reference to the block end (live out: its range has a later block) or its last reference, positions
    taken from the weight pass's walk order (statement order inside the block). Two webs interfere when their
    intervals overlap in a shared block; a use and a definition at the same tuple do not overlap."""
    BIG = 1 << 30

    def __init__(self, collected):
        self.passes, self.served, self.orders = collected[:3]
        self._pos = {}

    def web(self, lb, k):
        """(pass index, web dict) of lb's latest weighting at or before pass index k"""
        for j in range(min(k, len(self.passes) - 1), -1, -1):
            if lb in self.passes[j]:
                return j, self.passes[j][lb]
        return None

    def blocks(self, lb, k):
        w = self.web(lb, k)
        if not w: return set()
        d = w[1]
        return ({b for b, _, _ in d['refs']} | {b for b in d['live'] if b is not None}) - {65535, -1}

    def pos(self, b, j, tup):
        """a tuple's position in block b: one order merged over every weight pass's walk of b (a later walk lists only
        the webs it re-weighs; a tuple it adds, a reload or marker, goes right after the known tuple before it)"""
        if b not in self._pos:
            seq = []; at = {}
            for o in self.orders:
                prev = None
                for lb, t, kd in o.get(b, ()):
                    if t in at:
                        prev = t; continue
                    i = (seq.index(prev) + 1) if prev is not None else 0
                    seq.insert(i, t); at[t] = True; prev = t
            self._pos[b] = {t: i for i, t in enumerate(seq)}
        return self._pos[b].get(tup)

    def interval(self, lb, k, b, j=None):
        w = self.web(lb, k)
        if not w: return None
        jw, d = w; j = max(jw, j or 0)
        if b in d.get('thru', ()): return (-1, self.BIG)
        ps = [self.pos(b, j, t) for bb, t, _ in d['refs'] if bb == b]
        ps = [p for p in ps if p is not None]
        if not ps:
            return (-1, self.BIG) if b in d['live'] else None
        rng = self.blocks(lb, k)
        start = -1 if b in d.get('livein', ()) else min(ps)
        end = self.BIG if any(x > b for x in rng) else max(ps)
        return (start, end)

    def interferes(self, a, b, k):
        wa, wb = self.web(a, k), self.web(b, k)
        if not wa or not wb: return False
        j = max(wa[0], wb[0])
        for blk in self.blocks(a, k) & self.blocks(b, k):
            ia, ib = self.interval(a, k, blk, j), self.interval(b, k, blk, j)
            if ia and ib and ia[0] < ib[1] and ib[0] < ia[1]:
                return True
        return False


# ------------------------------------------------------------------ step 3: input deltas from a source edit (BACKEND 92)
def source_edit(before, after):
    """the literal edits between two versions of a source file with the same line count: [(line, old, new)] for
    every changed line whose only difference is integer literals (1-based line numbers)"""
    import re
    A = open(before).read().split('\n'); B = open(after).read().split('\n')
    if len(A) != len(B):
        raise ValueError('source_edit: line counts differ (%d, %d)' % (len(A), len(B)))
    num = re.compile(r'(?<![\w.])(-?\d+)(?![\w.])')
    out = []
    for k, (a, b) in enumerate(zip(A, B), 1):
        if a == b: continue
        if num.sub('#', a) != num.sub('#', b):
            raise ValueError('source_edit: line %d changes more than literals' % k)
        for x, y in zip(num.findall(a), num.findall(b)):
            if x != y: out.append((k, int(x), int(y)))
    return out


def const_moves(tr, edit, src=None):
    """the trace's references of each edited literal: the refs of a candidate `const <old>` on the edited line (trace
    lines are function-relative). The offset is one that puts a `const <old>` reference on every edited line; with
    the source text (src), the one whose trace lines also reference the named candidates the edited lines spell
    (`int count = 0;` -> `_count`). -> (offset, [dict(q, num, f, label, ref, line, new)]) over every weight pass"""
    import re
    want = {}
    for line, old, new in edit:
        want.setdefault(line, []).append((old, new))
    blines = collections.defaultdict(set)   # trace line -> const values referenced there
    names = collections.defaultdict(set)    # trace line -> named candidates referenced there
    for b in tr['blocks']:
        for l, refs in b['refs'].items():
            for x in refs:
                if len(x) > 3 and x[3] is not None:
                    if l.startswith('const '): blines[x[3]].add(l.split('#')[0][6:])
                    elif l.startswith('_'): names[x[3]].add(l.split('#')[0][1:])
    offs = None
    for line, ch in want.items():
        o = {line - tl for tl, vals in blines.items() if all(str(old) in vals for old, _ in ch)}
        offs = o if offs is None else offs & o
    if not offs:
        raise ValueError('const_moves: no line offset puts the edited constants on the edited lines')
    text = open(src).read().split('\n') if src else None
    def named(o):
        if not text: return 0
        return sum(1 for line in want if set(re.findall(r'[A-Za-z_]\w*', text[line - 1])) & names.get(line - o, set()))
    off = max(offs, key=lambda o: (named(o), -abs(o)))
    moves = []
    for b in tr['blocks']:
        for l, refs in b['refs'].items():
            if not l.startswith('const '): continue
            for x in refs:
                if len(x) > 3 and x[3] is not None and x[3] + off in want:
                    for old, new in want[x[3] + off]:
                        if l.split('#')[0] == 'const %d' % old:
                            moves.append(dict(q=int(b['npass']), num=int(b['num']), f=int(b['factor']), label=l, ref=x,
                                              line=x[3], new='const %d' % new))
    return off, moves


def edit_deltas(tr, moves, F=None):
    """the allocator inputs a literal edit changes, from the trace alone:
    - every block where a moved reference stands gains the new constant as a candidate: n_b + 1 (minus one when
      the old constant has no reference left there);
    - the old constant's priority weight in the block drops by the moved references' weights;
    - the old constant's pieces lose the moved references' benefit weights at their own weight pass (a store into
      memory +1 * f_b, into a register candidate 0: BACKEND 68);
    - the new constant is a new web: its references are the moved ones, its live-through blocks those of the old
      web (first weight pass) between the first and last moved reference.
    -> dict(E (inverse.Fn.prio_all edits), dprio {served i}, dben {served i}, new [dict(label, R {num: refs}, L)])"""
    F = F or PFn(tr)
    first = min(m['q'] for m in moves)
    q1 = [m for m in moves if m['q'] == first]
    E = {}
    for num in sorted({m['num'] for m in q1}):
        rec = next(bb for bb in tr['blocks'] if int(bb['npass']) == first and int(bb['num']) == num)
        here = [m for m in q1 if m['num'] == num]
        d = len({m['new'] for m in here})
        for l in {m['label'] for m in here}:
            if not [x for x in rec['refs'][l] if not (len(x) > 3 and x[3] in {m['line'] for m in here})]:
                d -= 1
        if d: E[('nb', num)] = d
    # a constant's priority weight in a block is the sum of its reference weights there (the entry load aside):
    # the old constant's pieces lose the moved ones (r18 const 0#1de: b1 2 -> 0, b19 1 -> 0)
    for m in moves:
        if m['ref'][0]:
            k = ('w', m['num'], m['label']); E[k] = E.get(k, 0) - m['ref'][0]
    dprio, _ = F.deltas(E)
    dben = {}
    # benefit: each reference carries its own weight at each weight pass (BACKEND 68: a store of the constant into
    # memory +1, into a register candidate 0, the entry load -1; the weight of a store changes once its target is
    # decided), so a piece loses the weights of the moved references at its own weight pass
    olds = {m['label'] for m in moves}
    for i, s in enumerate(F.S):
        if s['label'] not in olds or F.q[i] is None: continue
        d = -sum(m['ref'][0] * m['f'] for m in moves if m['q'] == F.q[i] and m['label'] == s['label'])
        if d: dben[i] = d
    news = {}
    for m in q1:
        w = news.setdefault(m['new'], dict(label=m['new'] + '#new', R=collections.defaultdict(list), L=set(), old=set()))
        w['R'][m['num']].append(m['ref']); w['old'].add(m['label'])
    for w in news.values():
        lo, hi = min(w['R']), max(w['R'])
        span = {b['num'] for b in F.passes[first] if any(l in b['R'] or l in b['L'] for l in w['old'])}
        w['L'] = {n for n in span if lo < n < hi and n not in w['R'] and n != 65535}
        w['R'] = dict(w['R'])
        w['benefit'] = sum(x[0] * m['f'] for m in q1 if m['new'] + '#new' == w['label'] for x in [m['ref']])
    return dict(E=E, dprio=dprio, dben=dben, new=list(news.values()))


# ------------------------------------------------------------------ step 4: pass ends, carry-over and the cut (BACKEND 92)
class Predict:
    """Predict the passes after a source edit from ONE trace (tracecorpus pickle entry `tr` + the resplit.collect(log,
    order=True) of the same compile) and the edit's input deltas (edit_deltas()).

    1. Replay (PFn.simulate with the deltas) up to the first serve whose outcome differs from the trace: there the
       compiles diverge (the trace's later passes are the old compile's world).
    2. From that serve on, step the allocator itself:
       - worklist of a pass: the undecided pieces alive at it, by priority (prio_all with the edit) then tie key;
       - a web's registers: its logged set replayed with the predicted registers, corrected for decided pieces whose
         register changed; a web never logged: its class minus the per-block base and the registers of the decided
         pieces it interferes with (Live);
       - pick: lowest score over the available registers (neighbours with benefit > 0: their noted preferences, 100 *
         benefit for one with a single register left; minus the piece's own preferences), ties eax ecx edx esi edi ebx;
       - pass end: the serve that leaves an interfering web (any benefit) with no register (BACKEND 87, 91);
       - carry-over: the pieces below the trigger keep their priority into the next pass;
       - cut: the starved webs, split into runs of their blocks that a block with no free register (held = per-block
         base + the decided registers busy there) separates; references inside such a block form their own piece for a
         constant and go to memory for a variable (BACKEND 92: the runs approximate the region/walk markers)."""

    def __init__(self, tr, col, deltas=None, newwebs=()):
        import resplit  # noqa: F401
        self.tr = tr; self.col = col; self.F = F = PFn(tr)
        self.L = Live(col)
        self.d = deltas or dict(E={}, dprio={}, dben={}, new=[])
        self.P = F.prio_all(self.d['E'])
        self.S = F.S
        self.flat = [t for sv in col[1] for t in sv]
        self.keyof = {}
        for s in self.S: self.keyof.setdefault(s['name'], s['key'])
        self.serves, self.cls = conflicts(col)
        self.wflags = {}
        for s in self.serves: self.wflags.update(s['wflags'])
        self.base = self._base()
        for w in self.d.get('new', ()):
            self._inject(w)

    # -- inputs
    def _base(self):
        """per block: the registers its traced held sets carry that no served piece explains (calls, fixed registers)"""
        base = {}
        for k, sv in enumerate(self.col[1]):
            for t in sv:
                for P in t.get('parts', ()):
                    for e in P['ev']:
                        if e[0] != 'f' or e[1] == 65535: continue
                        b = e[1]; i = self.F.lab2i.get(t['name'], 0)
                        busy = {self.S[j]['reg'] for j in range(i + 1) if self.S[j]['reg'] and b in self.S[j]['mblocks']}
                        x = set(e[2]) - busy
                        base[b] = base[b] & x if b in base else x
        return base

    def _inject(self, w):
        """the edit's new web as a Live web at the first weight pass: its references are the moved tuples"""
        tr, L = self.tr, self.L
        q = min(m for m in [1])
        refs = []
        for num, xs in w['R'].items():
            for x in xs:
                t = self._tuple(q - 1, num, x[3], w['old'])
                if t is not None: refs.append((num, t, 'u'))
        lo, hi = min(w['R']), max(w['R'])
        live = set(w['R']) | set(w['L'])
        L.passes[q - 1][w['label']] = dict(refs=refs, live=live, livein=live - {lo}, thru=set(w['L']))
        self.wflags[w['label']] = (0, 0xd)

    def _tuple(self, k, num, line, labels):
        """the tuple of a traced reference: the log's refs of the same label and block, in walk order, zipped with the
        trace's (whose entry loads and reloads have no tuple)"""
        for lb in labels:
            d = self.col[0][k].get(lb)
            rec = next((b for b in self.tr['blocks'] if int(b['npass']) == k + 1 and int(b['num']) == num), None)
            if not d or not rec or lb not in rec['refs']: continue
            xs = [x for x in rec['refs'][lb] if x[2] not in (355, 356) and x[3] is not None]
            ts = [t for b, t, kd in d['refs'] if b == num]
            for x, t in zip(xs, ts):
                if x[3] == line: return t
        return None

    def prio(self, lb, p):
        qs = [q for (q, l) in self.P if l == lb and q <= p] if not hasattr(self, '_pq') else self._pq.get(lb, [])
        qs = [q for q in qs if q <= p]
        return self.P[(max(qs), lb)] if qs else None

    def benefit(self, lb, p):
        if lb in getattr(self, '_ben_new', {}): return self._ben_new[lb]
        i = self.F.lab2i.get(lb)
        if i is not None: return self.S[i]['benefit'] + self.d['dben'].get(i, 0)
        qs = [q for q in self.F.passes if q <= p and any(lb in b['R'] for b in self.F.passes[q])]
        if not qs: return 0
        return sum(b['ben'].get(lb, 0) for b in self.F.passes[max(qs)])

    def name(self, lb): return lb.rsplit('#', 1)[0]

    # -- the run
    def run(self, last_pass, verbose=False):
        """-> list of serves dict(npass, label, reg, split, prio, starved) from the divergence to last_pass; sets
        self.div (trace index of the first serve whose pass end differs) and self.notes"""
        F, S, L = self.F, self.S, self.L
        self._pq = collections.defaultdict(list)
        for (q, l) in self.P: self._pq[l].append(q)
        reg0 = F.simulate(dprio=self.d['dprio'], dben=self.d['dben'])
        regof = lambda i: (reg0.get(i) if S[i]['reg'] else None)
        # 1. replay until the first serve whose pass end differs. A displaced web's remaining set is the logged one,
        # corrected for the serves (this one and the earlier ones that displaced it) whose register the replay changed
        hist = collections.defaultdict(list); C = set(); div = None; self.notes = []
        def left(i, w):
            x = set(self.serves[i]['left'][w])
            for j in hist[w] + [i]:
                if j in C:
                    old = S[j]['reg']
                    if old and not any(S[jj]['reg'] == old for jj in hist[w] + [i] if jj not in C): x.add(old)
            for j in hist[w] + [i]:
                if j in C and regof(j): x.discard(regof(j))
            return x
        for i, s in enumerate(self.serves):
            if S[i]['reg'] and regof(i) != S[i]['reg']: C.add(i)
            starved = [w for w in s['webs'] if not left(i, w)]
            logged = [w for w in s['webs'] if not s['left'][w]]
            if S[i]['split'] and not logged:
                self.unexplained = getattr(self, 'unexplained', 0) + 1   # a pass end no logged web explains: kept
            elif bool(starved) != S[i]['split']:
                div = i; break
            if S[i]['split']:
                lost = sorted(set(w for w in s['webs'] if not s['left'][w]) - set(starved))
                if lost: self.notes.append('pass %d %s: visit set loses %s (the trace\'s cut is kept)' % (S[i]['npass'], s['label'], ' '.join(lost)))
            for w in s['webs']: hist[w].append(i)
        if div is None: return []
        # rem at the divergent serve: each web's last logged set before it, corrected for the changed serves
        C.discard(div)
        rem = {}
        for w, h in hist.items():
            if h: rem[w] = left(h[-1], w)
        for w in self.serves[div]['webs']:   # first logged at the divergent serve: its set before that serve
            if w not in rem: rem[w] = set(self.serves[div]['left'][w]) | {S[div]['reg']}
        self.div = div
        self.reg = {S[i]['label']: regof(i) for i in range(div)}
        p = S[div]['npass']
        decided = {S[i]['label'] for i in range(div)}
        work = self._worklist(div, p, decided)
        changed = [S[i]['label'] for i in range(div) if S[i]['reg'] and regof(i) != S[i]['reg']]
        alive = set(work) | set(changed) | {w['label'] for w in self.d.get('new', ())}
        for s in self.serves[:div + 1]:   # the webs the trace's serves of this pass and the last displaced
            if s['k'] + 1 in (p - 1, p): alive |= set(s['webs'])
        cut = {w for i, s in enumerate(self.serves[:div]) if S[i]['split'] for w in s['webs'] if not s['left'][w]}
        cut |= {lb for i, t in enumerate(self.flat[:div]) if S[i]['split'] for lb, _, _ in t.get('cuts', ())}
        alive = {w for w in alive if (w not in decided or w in changed) and w not in cut}
        self.rem = rem; self.decided = decided; self.alive = alive
        for c in changed:   # a decided piece whose register changed gives the old one back to the webs it excluded
            j = F.lab2i[c]; old, new = S[j]['reg'], self.reg[c]
            if new is None: decided.discard(c)   # unserved now: a web again (benefit <= 0)
            for w in list(alive):
                if w == c or w not in rem or not L.interferes(c, w, p - 1): continue
                if old and not any(self.reg.get(d) == old and L.interferes(d, w, p - 1) for d in decided if d != c):
                    rem[w].add(old)
                if new: rem[w].discard(new)
        out = []
        while p <= last_pass:
            order = sorted(work, key=lambda lb: (-(self.prio(lb, p) if self.prio(lb, p) is not None else -10 ** 6),
                                                 -self.keyof.get(self.name(lb), 0)))
            trig = None
            for lb in order:
                ben = self.benefit(lb, p); av = self._avail(lb, p) if ben > 0 else []
                if not av:
                    out.append(dict(npass=p, label=lb, reg=None, split=False, prio=self.prio(lb, p), benefit=ben))
                    decided.add(lb); continue
                nb = [w for w in alive if w != lb and (w not in decided or self.reg.get(w) is None) and L.interferes(lb, w, p - 1)]
                r = self._pick(lb, av, nb, p)
                self.reg[lb] = r; decided.add(lb)
                starved = []
                for w in nb:
                    x = self._rem(w, p); x.discard(r)
                    if not x: starved.append(w)
                out.append(dict(npass=p, label=lb, reg=r, split=bool(starved), prio=self.prio(lb, p), benefit=ben,
                                starved=starved, avail=av))
                if starved:
                    trig = (lb, starved); break
            if not trig:
                break
            carried = [lb for lb in order if lb not in decided and lb not in trig[1]]
            pieces = self.cut(trig[1], p)
            for pc in pieces:
                self._new_piece(pc, p + 1)
            work = carried + [pc['label'] for pc in pieces]
            alive = (alive | {pc['label'] for pc in pieces}) - set(trig[1])
            self.alive = alive
            p += 1
        return out

    def _worklist(self, div, p, decided):
        """the undecided pieces alive at pass p: every later serve of the trace born by p, and the webs the trace's
        serves of pass p displaced that it never served (cut at its pass end)"""
        F, S = self.F, self.S
        out = [S[j]['label'] for j in range(div, len(S)) if F.born[j] <= p]
        for s in self.serves[:div + 1]:
            if s['k'] + 1 != p: continue
            out += [w for w in s['webs'] if w not in F.lab2i]
        seen = set(); res = []
        for lb in out:
            if lb in seen or lb in decided: continue
            seen.add(lb); res.append(lb)
        return res

    def _class(self, lb):
        A = self.wflags.get(lb, (0, 0))
        return {'eax', 'ecx', 'edx', 'ebx'} if (A[0] & 0x80 and A[1] != 0xd) else set(REG6)

    def _rem(self, lb, p):
        """a web's remaining registers. A piece the trace served: its traced available set, corrected for the decided
        pieces whose register the prediction changed or that the trace decided only later. Otherwise: its class minus
        the base of its blocks and the registers of the decided pieces it interferes with."""
        if lb not in self.rem:
            F, S, L = self.F, self.S, self.L
            j = F.lab2i.get(lb)
            if j is not None and j >= self.div and S[j]['reg']:
                x = set(S[j]['avail'])
                before = {S[y]['label']: S[y]['reg'] for y in range(j)}
                for d in self.decided:
                    r = self.reg.get(d)
                    if r and before.get(d, 0) != r and L.interferes(lb, d, p - 1): x.discard(r)
                for d, r in before.items():
                    if r and self.reg.get(d, 0) != r and r not in x and L.interferes(lb, d, p - 1) and \
                            not any(self.reg.get(e) == r and L.interferes(lb, e, p - 1) for e in self.decided):
                        x.add(r)
            else:
                blocks = L.blocks(lb, p - 1)
                x = self._class(lb) - set().union(*[self.base.get(b, set()) for b in blocks] or [set()])
                for d in self.decided:
                    r = self.reg.get(d)
                    if r and r in x and L.interferes(lb, d, p - 1):
                        x.discard(r)
            self.rem[lb] = x
        return self.rem[lb]

    def _avail(self, lb, p):
        return [r for r in ORDER if r in self._rem(lb, p)]

    def _pick(self, lb, av, nb, p):
        sc = collections.Counter()
        for w in nb:
            if w in self.decided or self.benefit(w, p) <= 0: continue
            aw = self._rem(w, p)
            for r, v in self.F.pref.get(w, {}).items():
                if r in aw: sc[r] += v
            if len(aw) == 1: sc[next(iter(aw))] += 100 * self.benefit(w, p)
        i = self.F.lab2i.get(lb)
        if i is not None:
            for r, v in self.S[i]['own'].items(): sc[r] -= v
        return min(av, key=lambda r: (sc[r], ORDER.index(r)))

    # -- the cut
    def held(self, b):
        h = set(self.base.get(b, set()))
        for d in self.decided:
            r = self.reg.get(d)
            if r and b in self.L.blocks(d, 1 << 20):
                h.add(r)
        return h

    def trefs(self, lb, p):
        """{block: [(weight, def, opcode, line)]} of a web's references at its latest weighting before pass p (entry
        loads included); the edit's new web: the moved references, an entry load in its first block"""
        new = next((w for w in self.d.get('new', ()) if w['label'] == lb), None)
        if new:
            out = {b: [tuple(x) for x in xs] for b, xs in new['R'].items()}
            out[min(out)] = [(-1, False, 355, None)] + out[min(out)]
            return out
        qs = sorted(q for q in self._pq.get(lb, []) if q < p) or sorted(self._pq.get(lb, []))
        if not qs: return {}
        q = qs[-1]
        return {int(r['num']): list(r['refs'][lb]) for r in self.tr['blocks'] if int(r['npass']) == q and lb in r['refs']}

    def store_weight(self, b, line, p):
        """BACKEND 68: a store of a constant pays 1 when its destination is in memory, 0 when it is a register
        candidate; the destination is the variable the same line defines in the block, at its latest weighting"""
        best = None
        for r in self.tr['blocks']:
            if int(r['num']) != b or int(r['npass']) >= p: continue
            for l, xs in r['refs'].items():
                if l.startswith('const '): continue
                if any(x[1] and x[3] == line for x in xs):
                    if best is None or int(r['npass']) > best[0]: best = (int(r['npass']), l)
        if not best: return 1
        dest = best[1]
        return 0 if (dest in self.alive and dest not in self.decided) or self.reg.get(dest) else 1

    def cut(self, starved, p):
        """pieces of the starved webs: runs of their blocks (in block order) broken by a block with no free register;
        a run's references (entry loads included) make one piece, a constant's references in a fully held block make
        their own piece, a variable's go to memory"""
        out = []
        for w in starved:
            if not self.L.web(w, p - 1): continue
            cls = self._class(w)
            blocks = sorted(self.L.blocks(w, p - 1))
            tref = self.trefs(w, p)
            refb = set(tref) or {b for b, _, _ in self.L.web(w, p - 1)[1]['refs']}
            const = w.startswith('const ')
            runs = []; cur = []
            for b in blocks:
                if not (cls - self.held(b)):
                    if cur: runs.append(cur); cur = []
                    if const and b in refb: runs.append([b])
                    continue
                cur.append(b)
            if cur: runs.append(cur)
            n = 0
            d = self.L.web(w, p - 1)[1]
            for run in runs:
                R = [b for b in run if b in refb]
                if not R: continue
                lo, hi = min(R), max(R)
                n += 1
                out.append(dict(label='%s@%d.%d' % (w, p, n), parent=w, R=set(R), L={b for b in run if lo < b < hi and b not in refb},
                                refs=[x for x in d['refs'] if x[0] in R], trefs={b: tref.get(b, []) for b in R}))
        return out

    def _new_piece(self, pc, p):
        """a cut piece as a Live web of pass p - 1 (visible from pass p on). Benefit: its references' weights (a
        constant's stores re-weighed by store_weight), plus an entry load (-1 constant, -2 variable) when its first block
        has neither the parent's load nor a definition. Priority: sum over its blocks of n_b f w (w = the summed reference
        weights, loads aside) minus n_b f over the blocks it is only live through; n_b from the parent's latest weighting
        with the edit"""
        L = self.L
        k = p - 1
        while len(L.passes) <= k: L.passes.append(collections.OrderedDict()); L.orders.append({})
        L.passes[k][pc['label']] = dict(refs=pc['refs'], live=pc['R'] | pc['L'], livein=(pc['R'] | pc['L']) - {min(pc['R'])},
                                        thru=set(pc['L']))
        self.wflags[pc['label']] = self.wflags.get(pc['parent'], (0, 0))
        const = pc['parent'].startswith('const ')
        nb = {}
        for q in sorted(self.F.passes):
            if q >= p: break
            for b in self.F.passes[q]: nb[b['num']] = (b['nb'] + self.d['E'].get(('nb', b['num']), 0), b['f'])
        ben = 0; prio = 0
        first = min(pc['R'])
        xs0 = pc['trefs'].get(first, [])
        if not any(x[2] in (355, 356) or x[1] for x in xs0):
            ben -= 1 if const else 2
        for b in sorted(pc['R']):
            n, f = nb.get(b, (1, 1)); w = 0
            newweb = any(w['label'] == pc['parent'] for w in self.d.get('new', ()))
            for x in pc['trefs'].get(b, []):
                wt = x[0]
                if newweb and x[2] == 1 and x[3] is not None: wt = self.store_weight(b, x[3], p)
                ben += wt * f
                if x[2] not in (355, 356): w += wt
            prio += n * f * max(0, w)
        for b in pc['L']:
            n, f = nb.get(b, (1, 1)); prio -= n * f
        self.P[(p, pc['label'])] = prio; self._pq[pc['label']].append(p)
        self._ben_new = getattr(self, '_ben_new', {}); self._ben_new[pc['label']] = ben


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
