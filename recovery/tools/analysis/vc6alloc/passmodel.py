#!/usr/bin/env python3
"""passmodel.py: whole-function allocator replay with weight passes (w1 r93; BACKEND 76).

Built on inverse.Fn (tracecorpus inputs). Step 1 (this file): the traced worklists, with the neighbour terms of
the pick limited to candidates that exist when the piece is served. A piece made by a re-split exists from the
first weight pass whose block states carry it; a neighbour created later (a re-split piece of a web that is still
whole at this pass) does not score. Step 2 (pass ends, carry-over, re-split cuts) builds on it.

    passmodel.py replay TRACE_DIR [--only SYM,..] [--show N]   reproduce our own registers
    passmodel.py regions TRACE.pkl SYM LOG                         region partitions (BACKEND 75.4) replayed from
                                                                   modelled held sets (step 2a, w1 r94)
    perweb_rule(...)                                               the per-web placer's single-web markers from pwlog.py
                                                                   statement records (step 2c, w3i r26, BACKEND 102.18)
    run_start(...) / run_summary(...)                              the pieces a re-split cuts a web into, given its markers,
                                                                   and where each run starts (step 2d, w3m r1, BACKEND 102.27;
                                                                   pwlog.py runs)

    conflicts(LOG) / visit_set(...)                                exact conflict edges and the visit set
                                                                   (step 2b, w1 r96)
    visit_sets(starved, wflags) / visit_blocks(webs, blocks_of)    the commit's two visit sets and the blocks a
                                                                   partition visits (0x10725345; w1 r97, BACKEND 92)
    Live(log or collect(order=True))                               statement-level interference per weight pass
    source_edit / const_moves / edit_deltas                        a literal-only source edit -> block edits ->
                                                                   priority and benefit deltas (step 3, w1 r97)
    Predict(tr, collect, deltas).run(last_pass)                    replay to the first changed pass end, then step
                                                                   passes: pick, starve, cut, carry over (step 4)
    passmodel.py predict UNIT ADDR CAND.cpp --trace T --log L [--votes RI.json]
                                                                   a literal candidate's registers without a compile,
                                                                   diffed against the image's votes (w1 r98, BACKEND 96)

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
MAIN = os.environ.get("OPENSMACX_MAIN", "/home/fran6co/code/OpenSMACX")
import truth

ORDER = inverse.ORDER


_BLKIX = {}   # id(trace) -> (trace, label index), PFn._blk_by_lab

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

    def zero_ok(self, i):
        """the serve loop's weight-0 exception (0x10720935, w1h r121): a candidate popped with weight exactly 0 still
        goes to the splitter when its range starts and ends in one block ([c+0x28] == [c+0x30]), it is no constant
        (node kind 0x0d), its reference count [c+0x24] is above 2 and /Ot is on (0x107ac0b0). Weight < 0 never does.
        The range's block is read from the piece's own weight pass (one block, no pseudo edge block)."""
        s = self.S[i]
        if s['kind'] == 'const' or (s['refs'] or 0) <= 2:
            return False
        nums = set()
        for q in sorted((q for q in self.passes if q <= s['npass']), reverse=True):
            # the latest weight pass at or before its worklist that carries the label (a weight table is not
            # logged for every worklist)
            nums = {b['num'] for b in self.passes[q] if s['label'] in b['R'] or s['label'] in b['L']}
            if nums: break
        return len(nums) == 1 and 65535 not in nums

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
                b_ = s['benefit'] + dben.get(i, 0)
                if b_ <= 0 and s['benefit'] > 0 and not (b_ == 0 and self.zero_ok(i)):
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

    def pass_of(self, dprio=None, dkey=None, gone=()):
        """BACKEND 100: worklist membership. All webs and pieces wait in one queue ordered by (priority, key); a
        pass serves from its top until its trigger splits. A serve joins the first pass, from the one it became
        available in (its weight pass), whose trigger it outranks; past the last trigger, the last pass.
        -> {serve index: pass}. The trace's own triggers keep their passes."""
        S = self.S; dprio = dprio or {}; dkey = dkey or {}
        rank = lambda i: (S[i]['prio'] + dprio.get(i, 0), S[i]['key'] + dkey.get(i, 0), -i)
        trig = {}
        for i, s in enumerate(S):
            if s['split'] and i not in gone: trig[s['npass']] = i
        last = max(s['npass'] for s in S) if S else 0
        passes = sorted({s['npass'] for s in S})   # a pass may serve nothing (gen_terrain_poly pass 11)
        out = {}
        for i, s in enumerate(S):
            if s['split']: out[i] = s['npass']; continue
            a = min(self.q[i], s['npass']) if self.q[i] is not None else s['npass']
            p = next((x for x in passes if x >= a), last)
            while p in trig and not rank(i) > rank(trig[p]):
                p = next((x for x in passes if x > p), last + 1)
            out[i] = min(p, last)
        return out

    def pass_shift(self, dprio=None, dkey=None, gone=()):
        """the serves an edit moves to another pass: {index: new pass}, only where the rule reproduces the base's
        pass (8951 / 9028 traced serves of the w1 r93 corpus; the misses are unserved constants)"""
        if not (dprio or dkey): return {}
        base = self.pass_of(); now = self.pass_of(dprio, dkey, gone)
        return {i: now[i] for i in now if now[i] != base[i] and base[i] == self.S[i]['npass']}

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
    served = log[1] if isinstance(log, tuple) else resplit.collect(log)[1]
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


def region_rule(steps, cls, held_of, preds, succs=None):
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
        if j is None and succs is not None:
            # STEP2_RGSUCC (ef2 r90): then the successor edges ([B+0xc]): a successor already in a region (a loop
            # back edge's target, visited first) whose held set lacks one of the free registers. All 15 traced
            # joins in goody_box / enemy_strategy that no tried predecessor explains join a successor's region
            # (goody_box pass 7 b139 -> b140's region 6)
            for y in succs.get(st['b'], ()):
                r = reg.get(y)
                if r and free - rheld[r]:
                    j = r; break
        d = ('gj', j) if j else ('gn', n + 1)
        if not j: n += 1; j = n
        reg[st['b']] = j; rheld[j] |= held
        out.append((st, d))
    return out


def region_markers(reg, preds, bare=(), succs=None):
    """the marker step after the partition (0x10725482-0x1072560d, w4i r111, BACKEND 104.16): for each block B with
    a region, over its predecessor edges ([B+8]) and then its successor edges ([B+0xc]); a neighbour with no region
    counts as foreign. If some but not all predecessors share B's region: none shares it -> one marker at B's start,
    else a marker at the END of each foreign predecessor. The same over the successors: none shares it -> a marker
    at B's end, else one at the START of each foreign successor. reg {block: region}, preds {block: [pred blocks]}
    (any keys: records or numbers). A visited block with no free register (no region; `bare`) gets a marker at its
    start and one at its end (0x1072543d). -> {('start'|'end', block)}"""
    succ = collections.defaultdict(list)
    if succs is not None: succ.update(succs)   # the block's own successor list when known (traced [B+0xc])
    else:
        for b, ps in preds.items():
            for x in ps: succ[x].append(b)
    out = set()
    for B in bare:
        out.add(('start', B)); out.add(('end', B))
    for B, r in reg.items():
        if not r: continue
        for edges, mine, other in ((preds.get(B, ()), 'start', 'end'), (succ.get(B, ()), 'end', 'start')):
            if not edges: continue
            same = sum(1 for x in edges if reg.get(x) == r)
            if same >= len(edges): continue
            if not same: out.add((mine, B))
            else: out.update((other, x) for x in edges if reg.get(x) != r)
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
    for k, trig, steps in parts:   # --dump K: one partition's modelled regions as block spans (w3h r25)
        if k not in a.dump: continue
        import resplit
        cls = steps[0]['held'] | steps[0]['free']
        regs = collections.defaultdict(list); bad = 0; tm = {}
        for st, d in region_rule(steps, cls, hm(trig, cls), preds):
            td = st.get('dec')
            bad += not ((d is None and td is None) or (d and td and d[0] == td[0] and tm.setdefault(td[1], d[1]) == d[1]))
            regs[d[1] if d else None].append(st['num'])
        print('pass index %d (trigger %s): %d blocks, %d decisions differ from the trace' % (k, trig, len(steps), bad))
        for r, bs in regs.items():
            print('  %s: %s' % ('r%d' % r if r else 'no region', resplit.rng(sorted(set(bs)))))


# ------------------------------------------------------------------ step 2c: the per-web placer (BACKEND 75.5, 102.18)
CALLER_SAVED = {'eax', 'ecx', 'edx', 'ebx'}   # [0x107ac190] at run time (fitted on order_veh's 14 pm3 cuts, w3i r26)


def perweb_liveness(order, stm, succ, wid):
    """a web's live-in / live-out blocks from pwlog statement records (a use before a full definition: live in)"""
    gen = set(); kill = set()
    for b in order:
        seen = False
        for st in stm.get(b, ()):
            if not st['b9'] & 1: continue
            if not seen and any(o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid for o in st['src']): gen.add(b)
            if any(o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid and not o['fl'] & 0xf for o in st['dst']): seen = True
        if seen: kill.add(b)
    lin = set(gen); ch = True
    while ch:
        ch = False
        for b in reversed(order):
            if b not in lin and b not in kill and any(x in lin for x in succ.get(b, ())): lin.add(b); ch = True
    return lin, {b for b in order if any(x in lin for x in succ.get(b, ()))}


def perweb_rule(wid, cls, order, stm, succ, T0, carries, flags=0, regof=None, trace=None, why=None):
    """0x1072561a / 0x1072588b: the single-web markers of one starved web when the visit set has fewer than 3 webs
    (or the function fewer than 100 blocks; 0x107251e5). Inputs are pwlog.py statement records of the re-split:
    order = the blocks in list order, stm[b] = statements in program order, succ[b] = successors in edge order,
    T0[b] = [b+0x24] (registers taken at block entry), carries(stmt) = an earlier marker carries the web; regof(operand)
    overrides an operand's register (default: the traced one). -> markers [(kind, block, statement)]:
      pm1 before a use that finds no free register; pm3 before a call that leaves none ([stmt+0x12]&2); pm2 at the end
      of a block that leaves none; pm4 / pm5 at the end of a (first / continued) block whose successor another walk
      already reached. A marker before the end tuple is merged into instead of a new one (same cut).
    The walk (w3i r26, read from the code and checked on 198 of 204 traced calls):
      - blocks in list order; a member block not finished ([b+0x3c]) starts a walk: free set S = {} if no walk reached
        it ([b+0x38] == 0), else the whole class (a block whose earlier walk stopped inside it), flag 1;
      - a walk that ends with registers left and the web live out pushes the successors with the web live in, level by
        level (each level in reverse push order), flag 0. One S object is shared: a block starts from the S the block
        processed just before it left, not necessarily its predecessor's;
      - per statement: an earlier marker carrying the web clears F (flag 1) or ends the walk (flag 0); a use with F
        empty cuts (pm1) and restarts F = class - T, ending the walk under flag 0; a use with F left saves S = F;
        a hard register source of width != 3 leaves F; a last use (fl 0x1000, not 0x80) leaves T; a destination
        register leaves F and joins T; a clobber set (operand kind 0xa: the callee's eax/ecx/edx) leaves F;
        a full definition of the web restarts F = class - T (and ends the walk under flag 0).
    why (a list) receives (block, statement, register, holder) for each register taken from F."""
    REGN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}
    regof = regof or (lambda o: REGN.get(o['reg']))
    cls = set(cls); out = []
    lin, lout = perweb_liveness(order, stm, succ, wid)
    member = lin | lout | {b for b in order if any(o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid
                                                   for st in stm.get(b, ()) for o in st['src'] + st['dst'])}
    m38 = {}; m3c = {}; cnt = 0; S = set(); own = set(); ownpos = set()

    def endmark(b, kind):
        sts = stm.get(b, [])
        if len(sts) >= 2 and sts[-2]['b8'] == 0x1b: own.add(sts[-2]['t'])
        elif sts: ownpos.add(sts[-1]['t'])
        out.append((kind, b, None))

    def take(F, b, st, rs, who):
        if why is not None:
            for r in set(rs) & F: why.append((b, st['t'], r, who))
        F -= set(rs)

    def block(b, flag):
        nonlocal S
        T = set(T0.get(b, ())); F = set(S)
        if trace is not None: trace.append((b, flag, frozenset(S)))
        for st in stm.get(b, ()):
            if st['t'] in ownpos or (not st['b9'] & 1 and st['b8'] == 0x1b and (st['t'] in own or carries(st))):
                if flag: F = set()
                else: return 0
            if not st['b9'] & 1: continue
            if st['op'] != 0x164:
                for o in st['src']:
                    if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:
                        if F: S = set(F)
                        else:
                            F = cls - T; out.append(('pm1', b, st['t'])); ownpos.add(st['t'])
                            if not flag: return 0
            for o in st['src']:
                if o['kind'] != 1: continue
                r = regof(o); last = o['fl'] & 0x1000 and not o['fl'] & 0x80
                if o['ck'] == 2 and r and last: T.discard(r)
                elif o['ck'] == 1 and r:
                    if o['width'] != 3: take(F, b, st, [r], o['label'] or 'hard')
                    elif last: T.discard(r)
            if st['b12'] & 2 and not flags & 2:
                take(F, b, st, CALLER_SAVED, 'call')
                if not F:
                    F = cls - T - CALLER_SAVED; out.append(('pm3', b, st['t'])); ownpos.add(st['t'])
                    if not flag: return 0
            for o in st['dst']:
                if o['kind'] == 1:
                    r = regof(o)
                    if r and o['ck'] in (1, 2):
                        take(F, b, st, [r], o['label'] or 'hard')
                        if o['ck'] == 2 or o['width'] == 3: T.add(r)
                elif o['kind'] == 0xa:
                    take(F, b, st, o['set'] or (), 'clobber')
            if st['op'] != 0x163:
                for o in st['dst']:
                    if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:
                        if o['fl'] & 0xf: break
                        F = cls - T
                        if not flag: return 0
        if not flag: m3c[b] = m38.get(b)
        if F:
            S = set(F); return 1
        endmark(b, 'pm2'); return 0

    for b in order:
        if b not in member or m3c.get(b): continue
        cnt += 1; m3c[b] = cnt
        if not m38.get(b): S = set(); m38[b] = cnt
        else: S = set(cls)
        if not block(b, 1) or b not in lout: continue
        if any(m38.get(x) for x in succ.get(b, ())):
            endmark(b, 'pm4'); continue
        lev = []
        for x in succ.get(b, ()):
            if x in lin: lev.insert(0, x); m38[x] = cnt
        while lev:
            nxt = []
            for x in lev:
                if not block(x, 0) or x not in lout: continue
                if any(m38.get(y) and m38[y] != cnt for y in succ.get(x, ())):
                    endmark(x, 'pm5'); continue
                for y in succ.get(x, ()):
                    if not m38.get(y) and y in lin: nxt.insert(0, y); m38[y] = cnt
            lev = nxt
    return out


# ------------------------------------------------------------------ step 2d: where a piece's run starts (BACKEND 102.27)
def run_summary(wid, stm_b, carries):
    """0x10723db6, one block of the splitter's backward walk, for one web: (up, seen, last).
      up   [b+0x30]: a use with no definition or marker above it (live in from the top);
      seen [b+0x34]: a definition or a marker carrying the web (the block is not transparent);
      last [b+0x2c]: a use or full definition with no definition or marker below it (the block's end has the web).
    A destination of the web (any width) ends liveness; only a full one ([op+0x10] & 0xf == 0) sets seen / last.
    Uses never set seen. Reload tuples (0x163) are ordinary definitions."""
    live = up = seen = last = False
    for st in reversed(stm_b):
        if not st['b9'] & 1:
            if st['b8'] == 0x1b and carries(st):
                seen = True; live = False
            continue
        for o in st['dst']:
            if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:
                if not seen and not o['fl'] & 0xf: last = True; seen = True
                live = False
        for o in st['src']:
            if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:
                if not seen: last = True
                live = True
    up = live
    return up, seen, last


def run_start(wid, order, stm, succ, carries, summ=None, avand=False, hot=None):
    """The piece builder after the splitter's walk (0x107240bd, 0x10724278, 0x107244da; read from the code and checked
    on enemy_strategy's 61 re-splits, w3m r1): which blocks each new piece of web `wid` covers, and so where its runs
    start. Inputs as perweb_rule (pwlog.py statement records: order, stm, succ by block record, carries(stmt));
    summ[b] = (up, seen, last) overrides run_summary (a traced walk).
      live  backward: in = up | (out & ~seen), out = OR of the successors' in (least fixpoint over the visit list;
            a block outside it contributes nothing);
      avail forward: in = live in & OR of the predecessors' avail out; out = ((in & ~seen) | last) & live out.
      So a piece is present at a block's entry only if some predecessor delivers it at its end: a block cut by a
      marker with no later reference delivers nothing, and every successor that has no other delivering
      predecessor (an edge block holding a reload counts) starts its run at its own first reference.
      pieces: an available entry joins every delivering predecessor's exit; a transparent block joins entry and exit.
    -> dict(livein, liveout, availin, availout: sets of blocks; piece: {(b, 'in'|'out'): component id};
            starts: [(b, kind, stmt)] for a use that finds no piece live (the block is not available in, or a marker
            stands above it in the block). The rebuild (0x10724868) reloads in front of it into the block's exit
            piece ('exit', 0x107249ac: nothing but uses between it and an available end), or into a new piece
            ('new', 0x10724b0d: more uses follow before a cut), or drops the reference to memory ('mem', the run's
            only use, 0x10724ce3); [(p, 'edge', b)]: a predecessor p of an available block b that
            does not deliver the piece gets a reload on the edge p -> b (0x10711a56; into p's end when p has one
            successor, else into a new edge block)."""
    # hot (step2 STEP2_COW): the blocks that can reference the web or carry a marker; the others summarize to
    # (False, False, False) and have no events, so they are not walked
    F3 = (False, False, False)
    if hot is not None and summ is None and os.environ.get('STEP2_COW', '1') == '1':
        return _run_start_hot(wid, order, stm, succ, carries, avand, hot)
    summ = summ or {b: (run_summary(wid, stm.get(b, ()), carries) if hot is None or b in hot else F3) for b in order}
    preds = collections.defaultdict(list)
    for b in order:
        for x in succ.get(b, ()):
            if x in summ: preds[x].append(b)
    up = {b for b in order if summ[b][0]}; seen = {b for b in order if summ[b][1]}; last = {b for b in order if summ[b][2]}
    lin = set(up); lout = set(); ch = True
    while ch:
        ch = False
        for b in reversed(order):
            o = any(x in lin for x in succ.get(b, ()))
            if o and b not in lout: lout.add(b); ch = True
            if o and b not in seen and b not in lin: lin.add(b); ch = True
    ain = set(); aout = last & lout; ch = True
    if os.environ.get('STEP2_AVGFP', '0') == '1':
        # (test, ef2 r90) availability as the greatest fixpoint: start from every live block available and drop
        # blocks with no delivering predecessor until stable (a loop's back edge delivers unless shown otherwise)
        ain = set(b for b in lin if preds[b]); aout = (((ain - seen) | last) & lout)
        while ch:
            ch = False
            for b in order:
                i = b in lin and (all if avand else any)(p in aout for p in preds[b]) and bool(preds[b])
                if not i and b in ain: ain.discard(b); ch = True
                o = b in lout and (b in last or (b in ain and b not in seen))
                if not o and b in aout: aout.discard(b); ch = True
        ch = False
    while ch:
        ch = False
        for b in order:
            i = b in lin and (all if avand else any)(p in aout for p in preds[b]) and bool(preds[b])
            if i and b not in ain:
                ain.add(b); ch = True
                if b not in seen and b in lout and b not in aout: aout.add(b)
    par = {}

    def find(x):
        while par.setdefault(x, x) != x: x = par[x]
        return x

    def union(a, b_): par[find(a)] = find(b_)
    for b in order:
        if b in ain:
            for p in preds[b]:
                if p in aout: union((b, 'in'), (p, 'out'))
            if b in aout and b not in seen: union((b, 'in'), (b, 'out'))
        if b in aout: find((b, 'out'))
    piece = {k: find(k) for k in list(par)}
    starts = []
    ref = lambda ops: any(o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid for o in ops)
    for b in order:
        ev = []                                        # the web's events in program order: 'm', 'u', 'd'
        for st in (stm.get(b, ()) if hot is None or b in hot else ()):
            if not st['b9'] & 1:
                if st['b8'] == 0x1b and carries(st): ev.append(('m', st['t']))
                continue
            for o in st['src']:                        # each operand is one use: a second one in the same tuple
                if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:     # finds the first one's piece
                    ev.append(('U' if o['fl'] & 0xf else 'u', st['t']))
            if ref(st['dst']): ev.append(('d', st['t']) if st['op'] != 0x163 else ('r', st['t']))
        if ev and ev[-1][0] == 'r' and os.environ.get('STEP2_ENDRELOAD', '1') == '1':
            # STEP2_ENDRELOAD (ef5 r100): an edge reload an earlier commit put at the block's end (0x10711a56, a
            # predecessor with one successor) is no definition below a use: the use still joins the end piece
            # (go_to pass 4, _order#17: b1 = marker, use 14001088, reload; the trace's #82 keeps [1, 11, ...],
            # the model sent the use to memory and its piece lacked b1, so _order#bc had no twin and serve 70
            # missed the 'one' note that moves _source_y#7e from ebx to esi)
            ev = ev[:-1]
        ev = [(('d' if k == 'r' else k), t) for k, t in ev]
        live = b in ain
        for i, (k, t) in enumerate(ev):
            if k == 'm': live = False
            elif k == 'd': live = True
            elif not live and k == 'U':
                starts.append((b, 'new', t)); live = True      # a partial operand ([op+0x10] & 0xf) is never dropped
            elif not live:
                # 0x107244da's flags, read backward from the block's end: 0x40 = joined to the end piece (no definition
                # or marker below and the piece is available out); 0x10 = the run's last use (no use below before a
                # definition, a marker or an end where the piece is not available)
                below = [x for x, _ in ev[i + 1:]]
                tail = below[:next((j for j, x in enumerate(below) if x not in 'uU'), len(below))]
                cut = len(tail) < len(below)
                to_end = not cut and b in aout
                kind = 'exit' if to_end else ('new' if tail else 'mem')
                starts.append((b, kind, t))
                live = kind != 'mem'
        if not stm and b in lin and b not in ain and summ[b][0]: starts.append((b, 'use', None))
        if b in ain:
            for p in preds[b]:
                if p not in aout: starts.append((p, 'edge', b))
    return dict(livein=lin, liveout=lout, availin=ain, availout=aout, piece=piece, starts=starts)


_PREDC = [None]


def _run_start_hot(wid, order, stm, succ, carries, avand, hot):
    """run_start with the blocks outside `hot` transparent (no reference, no carrying marker): the same least
    fixpoints as worklists from the hot blocks, and the per-block walks over hot / available blocks only (px r13;
    identical output, base_build's re-split pieces 3x faster)"""
    c = _PREDC[0]
    if c is None or c[0] is not order or c[1] is not succ:
        ins = set(order); preds = collections.defaultdict(list); pos = {}
        for n, b in enumerate(order):
            pos[b] = n
            for x in succ.get(b, ()):
                if x in ins: preds[x].append(b)
        c = _PREDC[0] = (order, succ, preds, pos)
    preds, pos = c[2], c[3]
    summ = {}
    for b in hot:
        if b in pos: summ[b] = run_summary(wid, stm.get(b, ()), carries)
    up = {b for b, x in summ.items() if x[0]}; seen = {b for b, x in summ.items() if x[1]}
    last = {b for b, x in summ.items() if x[2]}
    lin = set(up); lout = set(); q = list(lin)
    while q:
        x = q.pop()
        for b in preds.get(x, ()):
            lout.add(b)
            if b not in seen and b not in lin: lin.add(b); q.append(b)
    ain = set(); aout = last & lout
    if os.environ.get('STEP2_AVGFP', '0') == '1':
        raise ValueError('run_start hot path: STEP2_AVGFP unsupported')
    agg = all if avand else any
    q = [b for b in lin if preds.get(b)]
    while q:
        nq = set()
        for b in q:
            if b in ain or b not in lin: continue
            pr = preds.get(b, ())
            if pr and agg(p in aout for p in pr):
                ain.add(b)
                if b not in seen and b in lout and b not in aout: aout.add(b)
                for y in succ.get(b, ()):
                    if y in lin and y not in ain: nq.add(y)
                # an aout change can also enable any successor; ain change alone matters only via aout
        q = list(nq)
    par = {}

    def find(x):
        # the same roots as run_start's find; path halving only shortens the chains
        while par.setdefault(x, x) != x:
            px = par[x]; gp = par.setdefault(px, px); par[x] = gp; x = gp
        return x

    def union(a, b_): par[find(a)] = find(b_)
    for b in sorted(ain | aout, key=pos.__getitem__):
        if b in ain:
            for p in preds[b]:
                if p in aout: union((b, 'in'), (p, 'out'))
            if b in aout and b not in seen: union((b, 'in'), (b, 'out'))
        if b in aout: find((b, 'out'))
    piece = {k: find(k) for k in list(par)}
    starts = []
    ref = lambda ops: any(o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid for o in ops)
    for b in sorted((hot & set(pos)) | ain, key=pos.__getitem__):
        ev = []
        for st in (stm.get(b, ()) if b in hot else ()):
            if not st['b9'] & 1:
                if st['b8'] == 0x1b and carries(st): ev.append(('m', st['t']))
                continue
            for o in st['src']:
                if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:
                    ev.append(('U' if o['fl'] & 0xf else 'u', st['t']))
            if ref(st['dst']): ev.append(('d', st['t']) if st['op'] != 0x163 else ('r', st['t']))
        if ev and ev[-1][0] == 'r' and os.environ.get('STEP2_ENDRELOAD', '1') == '1':
            ev = ev[:-1]
        ev = [(('d' if k == 'r' else k), t) for k, t in ev]
        live = b in ain
        for i, (k, t) in enumerate(ev):
            if k == 'm': live = False
            elif k == 'd': live = True
            elif not live and k == 'U':
                starts.append((b, 'new', t)); live = True
            elif not live:
                below = [x for x, _ in ev[i + 1:]]
                tail = below[:next((j for j, x in enumerate(below) if x not in 'uU'), len(below))]
                cut = len(tail) < len(below)
                to_end = not cut and b in aout
                kind = 'exit' if to_end else ('new' if tail else 'mem')
                starts.append((b, kind, t))
                live = kind != 'mem'
        if not stm and b in lin and b not in ain and summ.get(b, (False,))[0]: starts.append((b, 'use', None))
        if b in ain:
            for p in preds[b]:
                if p not in aout: starts.append((p, 'edge', b))
    return dict(livein=lin, liveout=lout, availin=ain, availout=aout, piece=piece, starts=starts)


# ------------------------------------------------------------------ step 2b: the visit set (BACKEND 91)
REG6 = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi')
# STEP2_EBP (ef3 r93): a function compiled without a frame pointer (the SP3 jackal units: Video::decode_frame,
# BasePop::exec, NetSessionPickerWin::initialize) allocates ebp as a seventh register: the trace's available sets
# list it and serves take it. The full class of such a function is REG6 + ebp (Predict.full)
EBP = os.environ.get('STEP2_EBP', '1') == '1'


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
            reg = t['out'] if t['out'] in REG6 or (t['out'] == 'ebp' and EBP) else None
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
        if start == -1 and os.environ.get('STEP2_LIVEINDEF', '1') == '1':
            # STEP2_LIVEINDEF (ef2 r90): a web whose first reference in the block (walk order) is a definition only
            # (no use at that tuple) is not live into it for the overlap, whatever the weight log's live-in flag says
            # (diplomacy_check pass 13: tmpbec#da is defined at b221's fourth tuple, after the pass-12 piece
            # [210, 214, 215, 221]'s last use; the log marks it live in, so the piece lost eax, which the trace
            # gives it as ?DiploScratchFA3C#148)
            fr = [(self.pos(b, j, t), kd) for bb, t, kd in d['refs'] if bb == b and self.pos(b, j, t) is not None]
            if fr:
                p0 = min(x for x, _ in fr)
                if all(kd == 'd' for x, kd in fr if x == p0): start = p0
        
        end = self.BIG if any(x > b for x in rng) else max(ps)
        return (start, end)

    def interferes(self, a, b, k):
        wa, wb = self.web(a, k), self.web(b, k)
        if not wa or not wb: return False
        j = max(wa[0], wb[0])
        if os.environ.get('STEP2_DEFIFR', '0') == '1':
            # (ef2 r90) interference made at definitions (the conflict sets of a backward liveness walk): a and b
            # interfere when one is defined where the other is live after the definition; two webs that are only
            # live into a block together do not (give_hints pass 8: _this#112's last use and tmpa22#9d's definition
            # are one copy tuple in b162 and the weight pass has tmpa22 live into b162; the trace's commit of
            # _this#112 lists no tmpa22). Webs with no definition in the shared blocks fall back to the overlap
            sh = self.blocks(a, k) & self.blocks(b, k)
            anydef = False
            for x, y, wx in ((a, b, wa), (b, a, wb)):
                for blk in sh:
                    iy = self.interval(y, k, blk, j)
                    for bb, t, kd in wx[1]['refs']:
                        if bb != blk or kd != 'd': continue
                        pd = self.pos(blk, j, t)
                        if pd is None: continue
                        anydef = True
                        if iy and iy[0] <= pd < iy[1]: return True
            if anydef: return False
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
    # an edited line may name no candidate (`primary_state_.trailing_words_[1] = 6;`, w2b r80 e1): then the offset
    # that puts the whole function's names on their lines decides (line_offset), not the smallest one
    fo = line_offset(tr, src) if src else 0
    off = max(offs, key=lambda o: (named(o), -abs(o - fo)))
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
    LOAD = (355, 356)
    recs = {int(bb['num']): bb for bb in tr['blocks'] if int(bb['npass']) == first}
    def web_of(name):
        """the label of constant `name` at the first weight pass, its blocks and its entry-load blocks"""
        got = {}
        for num, bb in recs.items():
            for l, xs in bb['refs'].items():
                if l.split('#')[0] == name:
                    g = got.setdefault(l, dict(blocks=set(), loads=set()))
                    g['blocks'].add(num)
                    if any(x[2] in LOAD for x in xs): g['loads'].add(num)
        return got
    # BACKEND 96: a literal that already has a web joins it (no new web). Its entry load moves to the moved
    # reference's old load block when that block comes first (base_build v00: const 5's load b486 -> b1).
    exist = {}
    for nv in {m['new'] for m in q1}:
        ws = web_of(nv)
        if ws: exist[nv] = max(ws.items(), key=lambda kv: len(kv[1]['blocks']))
    for nv, (lab, g) in exist.items():
        olds = web_of(next(m['label'] for m in q1 if m['new'] == nv).split('#')[0])
        oldload = min((b for l, og in olds.items() if l in {m['label'] for m in q1 if m['new'] == nv} for b in og['loads']), default=None)
        cur = min(g['loads'], default=None)
        if oldload is not None and cur is not None and oldload < cur:
            if oldload not in g['blocks']: E[('nb', oldload)] = E.get(('nb', oldload), 0) + 1
            if not any(x[2] not in LOAD for x in recs[cur]['refs'][lab]): E[('nb', cur)] = E.get(('nb', cur), 0) - 1
    for num in sorted({m['num'] for m in q1}):
        rec = next(bb for bb in tr['blocks'] if int(bb['npass']) == first and int(bb['num']) == num)
        here = [m for m in q1 if m['num'] == num]
        webbed = {m['new'] for m in q1 if m['ref'][0] == 0} | set(exist)   # a new literal is a web only through a weight-0 reference
        d = len({m['new'] for m in here if m['new'] in webbed and not (m['new'] in exist and num in exist[m['new']][1]['blocks'])})
        for l in {m['label'] for m in here}:
            if not [x for x in rec['refs'][l] if not (len(x) > 3 and x[3] in {m['line'] for m in here})]:
                d -= 1
        if d: E[('nb', num)] = E.get(('nb', num), 0) + d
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
    # BACKEND 99: a constant is a candidate only while it has a reference of weight 0 (one that wants it in a
    # register; stores and compares against memory weigh 1 and take an immediate). An old constant web that loses
    # its last weight-0 reference is gone (w2b r80 e3: `parse_num(9, a2)` leaves const 6 no web), and a new
    # literal gets a web only through a weight-0 reference (e1's `= 9` store makes none).
    gone = set()
    for lab in {m['label'] for m in q1}:
        moved = {(m['num'], m['ref']) for m in q1 if m['label'] == lab}
        rest = [x for num, bb in recs.items() for x in bb['refs'].get(lab, ()) if x[2] not in LOAD and (num, x) not in moved]
        if not any(x[0] == 0 for x in rest):
            name = lab.split('#')[0]
            blocks = {b['num'] for b in F.passes[first] if lab in b['R'] or lab in b['L']} | \
                     {num for num, bb in recs.items() if lab in bb['refs']}
            for i, sv in enumerate(F.S):
                if sv['label'].split('#')[0] == name and \
                        set(F.label_range(sv['label'], F.q[i])) <= blocks | {65535}:
                    gone.add(i)
            for q, bl in F.passes.items():
                for b in bl:
                    for l in list(b['R']) + list(b['L']):
                        if l.split('#')[0] == name and b['num'] in blocks: E[('gone', b['num'], l)] = 1
    if gone:
        dprio, _ = F.deltas(E)
    news = {}
    for m in q1:
        if m['new'] in exist: continue
        if not any(x['ref'][0] == 0 for x in q1 if x['new'] == m['new']): continue
        w = news.setdefault(m['new'], dict(label=m['new'] + '#new', R=collections.defaultdict(list), L=set(), old=set()))
        w['R'][m['num']].append(m['ref']); w['old'].add(m['label'])
    for w in news.values():
        lo, hi = min(w['R']), max(w['R'])
        span = {b['num'] for b in F.passes[first] if any(l in b['R'] or l in b['L'] for l in w['old'])}
        w['L'] = {n for n in span if lo < n < hi and n not in w['R'] and n != 65535}
        w['R'] = dict(w['R'])
        w['benefit'] = sum(x[0] * m['f'] for m in q1 if m['new'] + '#new' == w['label'] for x in [m['ref']])
    return dict(E=E, dprio=dprio, dben=dben, new=list(news.values()), joined={nv: lab for nv, (lab, g) in exist.items()}, gone=gone)



# ------------------------------------------------------------------ step 3b: any edit, from the candidate's front end (BACKEND 99)
def _nclass(lb):
    import re
    n = lb.split('@')[0].split('#')[0]
    m = re.match(r'(tmp|local|sym)[0-9a-f]+$', n)   # compiler-numbered names renumber between compiles
    return m.group(1) if m else n


def line_offset(tr, src, near=None):
    """trace lines are function-relative: the offset (source line = trace line + offset) that puts the most named
    candidates' names on their reference lines"""
    import re
    text = open(src, errors='replace').read().split('\n')
    refs = collections.defaultdict(set)
    for b in tr['blocks']:
        if int(b['npass']) != 1: continue
        for l, xs in b['refs'].items():
            n = l.split('#')[0]
            if not n.startswith('_'): continue
            for x in xs:
                if len(x) > 3 and x[3] is not None: refs[x[3]].add(n[1:].split('_L')[0])
    lo = min(refs) if refs else 0
    best = (0, 0)
    rng = range(0, len(text)) if near is None else range(max(0, near - 80), near + 80)
    for o in rng:
        h = 0
        for tl, names in list(refs.items())[:400]:
            k = tl + o - 1
            if 0 <= k < len(text):
                ids = set(re.findall(r'[A-Za-z_]\w*', text[k]))
                h += len(names & ids)
        if h > best[0]: best = (h, o)
    return best[1]


def _linemap(srcA, srcB, offA, offB):
    """trace line of A -> trace line of B (None: the line is gone), through a difflib alignment of the sources"""
    import difflib
    A = open(srcA, errors='replace').read().split('\n'); B = open(srcB, errors='replace').read().split('\n')
    m = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, A, B, autojunk=False).get_opcodes():
        if tag == 'equal' or (tag == 'replace' and i2 - i1 == j2 - j1):
            for k in range(i2 - i1): m[i1 + k + 1] = j1 + k + 1
    return lambda tl: (m.get(tl + offA) - offB) if m.get(tl + offA) is not None else None


def _sig(tr, q, lmap=None):
    """{block: tuple of (class, line) of its non-load references at weight pass q}, lines through lmap"""
    out = {}
    for b in tr['blocks']:
        if int(b['npass']) != q or int(b['num']) == 65535: continue
        sg = []
        for l, xs in b['refs'].items():
            for x in xs:
                if len(x) > 3 and x[3] is not None and x[2] not in (355, 356):
                    sg.append((_nclass(l), lmap(x[3]) if lmap else x[3]))
        out[int(b['num'])] = tuple(sorted(sg, key=repr))
    return out


def _lines(tr, q):
    """{label: {(block, line)}} of the non-load references at weight pass q"""
    out = collections.defaultdict(set)
    for b in tr['blocks']:
        if int(b['npass']) != q: continue
        for l, xs in b['refs'].items():
            for x in xs:
                if len(x) > 3 and x[3] is not None and x[2] not in (355, 356): out[l].add((int(b['num']), x[3]))
    return out


def frontend_deltas(trA, trB, srcA, srcB, FA=None):
    """the allocator inputs any edit changes, from the candidate's first weight pass (its front-end output: webs,
    references and weights, live-through blocks, n_b) against the base's. Blocks are aligned by their references'
    (class, mapped line) sequence, webs by class and mapped reference lines. -> the edit_deltas() dict (E, dprio, dben,
    new) plus gone (base serve indices of webs the candidate no longer has), blockmap, webmap"""
    import difflib
    FA = FA or PFn(trA); FB = inverse.Fn(trB)
    offA = line_offset(trA, srcA); offB = line_offset(trB, srcB)
    lmap = _linemap(srcA, srcB, offA, offB)
    sa = _sig(trA, 1, lmap); sb = _sig(trB, 1)
    ka, kb = sorted(sa), sorted(sb)
    bmap = {}; chunks = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, [sa[k] for k in ka], [sb[k] for k in kb], autojunk=False).get_opcodes():
        if tag == 'equal' or (tag == 'replace' and i2 - i1 == j2 - j1):
            for k in range(i2 - i1): bmap[ka[i1 + k]] = kb[j1 + k]
        elif tag == 'replace':
            # BACKEND 100: an unequal chunk (a statement moved into both arms: w2c r82 pb, A b110-112 -> B b110-111)
            # pairs its blocks by shared mapped reference lines; the rest are deleted (A) or inserted (B)
            xa, xb = ka[i1:i2], kb[j1:j2]
            la_ = {a: {x[1] for x in sa[a]} for a in xa}; lb2 = {b: {x[1] for x in sb[b]} for b in xb}
            used = set()
            for a in xa:
                c = max(((len(la_[a] & lb2[b]), b) for b in xb if b not in used), default=(0, None))
                if c[0]: bmap[a] = c[1]; used.add(c[1])
            chunks.append((xa, [b for b in xb if b not in used]))
        elif tag == 'insert':
            chunks.append(([], kb[j1:j2]))
    inv = {v: k for k, v in bmap.items()}
    # webs at pass 1
    la, lb_ = _lines(trA, 1), _lines(trB, 1)
    blocksA = {b['num']: b for b in FA.passes[1] if b['num'] != 65535}; blocksB = {b['num']: b for b in FB.passes[1] if b['num'] != 65535}
    webA = {l for b in FA.passes[1] for l in list(b['R']) + list(b['L'])}
    webB = {l for b in FB.passes[1] for l in list(b['R']) + list(b['L'])}
    wm = {}
    byk = collections.defaultdict(list)
    for l in sorted(webB): byk[(_nclass(l), frozenset(ln for _, ln in lb_.get(l, ())))].append(l)
    for l in sorted(webA):
        k = (_nclass(l), frozenset(lmap(ln) for _, ln in la.get(l, ())))
        if byk.get(k): wm[l] = byk[k].pop(0)
    # second round: same class, most shared lines
    restB = {l for v in byk.values() for l in v}
    for l in sorted(webA):
        if l in wm: continue
        mine = {lmap(ln) for _, ln in la.get(l, ())}
        cands = [(len(mine & {ln for _, ln in lb_.get(x, ())}), x) for x in restB if _nclass(x) == _nclass(l)]
        cands = [c for c in cands if c[0]]
        if cands:
            x = max(cands)[1]; wm[l] = x; restB.discard(x)
    # block edits at pass 1, by pass-1 label
    E1 = collections.defaultdict(int); gone1 = set()
    for a in webA:
        if a not in wm: gone1.add(a); continue
        b = wm[a]
        for na, ba in blocksA.items():
            nb_ = bmap.get(na); bb = blocksB.get(nb_) if nb_ is not None else None
            wa = ba['R'].get(a); wb = bb['R'].get(b) if bb else None
            ina = wa is not None or a in ba['L']; inb = wb is not None or (bb is not None and b in bb['L'])
            if wa is not None and wb is not None and wa != wb: E1[('w', na, a)] += wb - wa
            elif wa is None and wb is not None and a in ba['L']: E1[('w', na, a)] += wb
            elif wa is not None and wb is None and inb: E1[('drop', na, a)] = 1
            elif ina and not inb: E1[('gone', na, a)] = 1
            elif not ina and inb:
                E1[('span', na, a)] = 1
                if wb: E1[('w', na, a)] += wb
    # propagate to the later passes: a later piece belongs to the pass-1 web of its class it shares most lines with
    E = dict()
    lq = {q: _lines(trA, q) for q in FA.passes}
    root = {}
    for q, ls in lq.items():
        for l, xs in ls.items():
            if q == 1: root[(q, l)] = l; continue
            best = max(((len(xs & la.get(w, set())), w) for w in webA if _nclass(w) == _nclass(l)), default=(0, None))
            if best[0]: root[(q, l)] = best[1]
    for q, bl in FA.passes.items():
        for blk in bl:
            if blk['num'] == 65535: continue   # pseudo blocks: several records under one number
            for l in list(blk['R']) + list(blk['L']):
                r = root.get((q, l)) if q != 1 else l
                if r is None: continue
                for kind in ('w', 'drop', 'gone', 'span'):
                    v = E1.get((kind, blk['num'], r))
                    if v: E[(kind, blk['num'], l)] = E.get((kind, blk['num'], l), 0) + v if kind == 'w' else 1
                if r in gone1: E[('gone', blk['num'], l)] = 1
    # n_b: the residual the reference edits do not explain, per aligned block
    for na, ba in blocksA.items():
        nb_ = bmap.get(na)
        if nb_ is None:
            E[('nb', na)] = -ba['nb']; continue
        R = dict(ba['R']); L = set(ba['L'])
        for k, v in E.items():   # as prio_all applies them
            if k[1] != na or k[0] == 'nb': continue
            if k[0] == 'w' and (k[2] in R or k[2] in L):
                if k[2] in L: L.discard(k[2]); R[k[2]] = 0
            elif k[0] == 'drop' and k[2] in R: del R[k[2]]; L.add(k[2])
            elif k[0] == 'gone': R.pop(k[2], None); L.discard(k[2])
        d = blocksB[nb_]['nb'] - (len(R) + ba['extra'])
        if d: E[('nb', na)] = d
    # inserted candidate blocks: synthetic base blocks (numbers 10**6 + B's), holding at every weight pass the base
    # pieces of the matched webs with the candidate's pass-1 weights, n_b and factor
    synth = collections.defaultdict(list)
    for xa, ins in chunks:
        for nb_ in ins:
            bb = blocksB.get(nb_)
            if bb is None: continue
            num = 10 ** 6 + nb_
            near = set(xa) | {inv[y] for y in (nb_ - 1, nb_ + 1) if y in inv}
            for q, bl in FA.passes.items():
                here = [b for b in bl if b['num'] in near]
                R = {}; L = set()
                for lb2, w in list(bb['R'].items()) + [(l, None) for l in bb['L']]:
                    a = next((k for k, v in wm.items() if v == lb2), None)
                    if a is None: continue
                    pcs = {l for b in here for l in list(b['R']) + list(b['L']) if (root.get((q, l)) if q != 1 else l) == a}
                    for l in pcs:
                        if w is None: L.add(l)
                        else: R[l] = w
                if R or L:
                    synth[q].append(dict(num=num, depth=bb['depth'], nb=bb['nb'], f=bb['f'], R=R, L=L,
                                         lines=collections.Counter(), ben={}, extra=bb['nb'] - len(bb['R'])))
    for q, bl in synth.items(): FA.passes[q].extend(bl)
    dprio, dben = FA.deltas(E)
    # pass 1 is the candidate's own: its priorities are exact even where blocks were inserted (no base number to key
    # an edit on); E carries the edit into the later passes
    PB1 = FB.prio_all({})
    for i, sv in enumerate(FA.S):
        m = wm.get(sv['label'])
        if FA.q[i] == 1 and m is not None and (1, m) in PB1 and (1, sv['label']) in FA.base_prio:
            d1 = PB1[(1, m)] - FA.base_prio[(1, sv['label'])]
            if d1: dprio[i] = d1
            else: dprio.pop(i, None)
            ba_ = sum(b['ben'].get(sv['label'], 0) for b in FA.passes[1]); bb_ = sum(b['ben'].get(m, 0) for b in FB.passes[1])
            if bb_ - ba_: dben[i] = bb_ - ba_
            else: dben.pop(i, None)
    gone = {i for i, s in enumerate(FA.S) if root.get((FA.q[i], s['label'])) in gone1 or s['label'] in gone1}
    # the candidate's new webs: their pass-1 priority and benefit from its own blocks, references on base blocks
    new = []
    PB = FB.prio_all({})
    for b in sorted(restB):
        R = collections.defaultdict(list); L = set()
        for nb_, bb in blocksB.items():
            na = inv.get(nb_)
            if na is None: continue
            if b in bb['R']:
                rec = next(x for x in trB['blocks'] if int(x['npass']) == 1 and int(x['num']) == nb_)
                for x in rec['refs'].get(b, ()):
                    if x[2] not in (355, 356):
                        R[na].append((x[0], x[1], x[2], x[3]))
            elif b in bb['L']: L.add(na)
        if not R: continue
        back = {}
        for l2, xs in la.items():
            for _, ln in xs:
                m2 = lmap(ln)
                if m2 is not None: back.setdefault(m2, ln)
        R = {na: [(x[0], x[1], x[2], back.get(x[3], x[3])) for x in xs] for na, xs in R.items()}
        ben = sum(blocksB[nb_]['ben'].get(b, 0) for nb_ in blocksB)
        old = {a for a in webA for na in R if a in blocksA.get(na, {'R': {}})['R']}
        new.append(dict(label=b.split('#')[0] + '#new' + b.split('#')[1], R=dict(R), L=L, old=old, benefit=ben, prio=PB.get((1, b))))
    return dict(E=E, dprio=dprio, dben=dben, new=new, gone=gone, blockmap=bmap, webmap=wm, offsets=(offA, offB), synth=dict(synth))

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
       - cut: the region rule (0x107251e5) over the starved webs' blocks with the predicted held sets; a web's
         references group by region (an unregioned block alone), and a group with fewer than two references (the
         entry-load group aside) or only definitions goes to memory (BACKEND 61.6, 96). Each pseudo-block record is a
         node of its own, with the edge lists, held sets and visit order of the base's partition of the same pass; a
         piece is live through the region blocks on a path between two of its reference blocks; n_b is recounted
         after the cut (BACKEND 100). Walk and single-web markers inside a region are not modelled.
       - entry: a serve moves to the first pass whose trigger it outranks (pass_of); a web the trace never serves
         that now outranks a trigger starts the stepping there (_unserved_entry, BACKEND 100).
    The replay part keeps the trace's register wherever the delta replay agrees with the plain replay; with
    self.cross the replay also stops where the edit moves a piece across a pass end (BACKEND 96)."""

    def __init__(self, tr, col, deltas=None, newwebs=()):
        import resplit  # noqa: F401
        self.tr = tr; self.col = col; self.F = F = PFn(tr)
        self.L = Live(col)
        self.d = deltas or dict(E={}, dprio={}, dben={}, new=[])
        for q, bl in self.d.get('synth', {}).items(): F.passes[q].extend(bl)   # frontend_deltas' inserted blocks
        self.P = F.prio_all(self.d['E'])
        self._nbdrop = collections.Counter()
        self._pq = collections.defaultdict(list)
        for (q, l) in self.P: self._pq[l].append(q)
        self.S = F.S
        self.flat = [t for sv in col[1] for t in sv]
        self.keyof = {}
        for s in self.S: self.keyof.setdefault(s['name'], s['key'])
        self.serves, self.cls = conflicts(col)
        self.full = set(REG6)
        if EBP and any('ebp' in (s.get('avail') or ()) for s in self.S): self.full.add('ebp')
        self.wflags = {}
        for s in self.serves: self.wflags.update(s['wflags'])
        self.base = self._base()
        for w in self.d.get('new', ()):
            self._inject(w)
            if w.get('prio') is not None:   # a front-end web (frontend_deltas): priced from the candidate's pass 1
                self.P[(1, w['label'])] = w['prio']; self._pq[w['label']].append(1)
                self._ben_new = getattr(self, '_ben_new', {}); self._ben_new[w['label']] = w['benefit']

    # -- inputs
    def _base(self):
        """per block: the registers its traced held sets carry that no served piece explains (calls, fixed registers)"""
        base = {}; allh = {}; unex = collections.defaultdict(set)
        self._basek = {}
        for k, sv in enumerate(self.col[1]):
            for t in sv:
                for P in t.get('parts', ()):
                    for e in P['ev']:
                        if e[0] != 'f' or e[1] == 65535: continue
                        b = e[1]; i = self.F.lab2i.get(t['name'], 0)
                        busy = {self.S[j]['reg'] for j in range(i + 1) if self.S[j]['reg'] and b in self.S[j]['mblocks']}
                        x = set(e[2]) - busy
                        self._basek.setdefault(b, []).append((k, x))
                        base[b] = base[b] & x if b in base else x
                        allh[b] = allh[b] & set(e[2]) if b in allh else set(e[2]); unex[b] |= x
        if os.environ.get('STEP2_BASEALL', '0') == '1':
            # STEP2_BASEALL (ef2 r90): a register every traced partition holds in the block, and that no served piece
            # explains in at least one of them, is the block's own (a call's scratch registers): one partition where
            # a piece's mblocks also cover the block no longer drops it (goody_box b139: edx, the pass-7 partition
            # has it held and free {esi}; the model's base lacked edx, free {edx, esi} opened a region there and cut
            # _x#155's definition from its use in b140). Held sets then match the trace's in 373/374 goody_box pass-7
            # records (was 368), but quick suite 967 -> 964 (dc -2, tour -1) and b139 still opens a region: the trace
            # joins region 6 with both tried predecessor regions holding its only free esi (one of 12 such joins in
            # 2,700 traced steps, unread). Off by default
            for b in allh: base[b] = allh[b] & unex[b]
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
        # passes whose blocks reference lb, indexed once per model (the scan over every pass's blocks per call was
        # 28 s of enemy_move's pass-56..62 step); built at the first call, after __init__'s synth blocks
        ix = getattr(self, '_benix', None)
        if ix is None:
            ix = self._benix = collections.defaultdict(list)
            for q in sorted(self.F.passes):
                seen = set()
                for b in self.F.passes[q]:
                    for l in b['R']:
                        if l not in seen: seen.add(l); ix[l].append(q)
        qs = [q for q in ix.get(lb, ()) if q <= p]
        if not qs: return 0
        return sum(b['ben'].get(lb, 0) for b in self.F.passes[qs[-1]])

    def name(self, lb): return lb.rsplit('#', 1)[0]

    # -- the run
    def run(self, last_pass, verbose=False):
        """-> list of serves dict(npass, label, reg, split, prio, starved) from the divergence to last_pass; sets
        self.div (trace index of the first serve whose pass end differs) and self.notes"""
        F, S, L = self.F, self.S, self.L
        gone = self.d.get('gone', set())
        self.dpass = F.pass_shift(self.d['dprio'], None, gone)
        reg0 = F.simulate(dprio=self.d['dprio'], dben=self.d['dben'], gone=gone, dpass=self.dpass)
        if self.dpass:
            self.notes_pass = ['%s: pass %d -> %d' % (S[i]['label'], S[i]['npass'], q) for i, q in sorted(self.dpass.items())]
        regnd = F.simulate()
        # the edit's effect only: where the delta replay agrees with the plain replay, the trace's register stands
        # (the plain replay is not exact on every function: base_build 0x4F81A0 differs at index 353)
        regof = lambda i: (S[i]['reg'] if reg0.get(i) == regnd.get(i) else reg0.get(i)) if S[i]['reg'] else None
        self.regof = regof
        # 1. replay until the first serve whose pass end differs. A displaced web's remaining set is the logged one,
        # corrected for the serves (this one and the earlier ones that displaced it) whose register the replay changed
        hist = collections.defaultdict(list); C = set(); div = None; self.notes = []
        cross = self._crossing() if getattr(self, 'cross', False) else None
        nx = self._new_entry()
        if nx is not None and (cross is None or nx < cross): cross = nx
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
            if S[i]['split'] and S[i]['reg'] and (i in gone or S[i]['benefit'] + self.d['dben'].get(i, 0) <= 0):
                # the edit removes the pass's trigger (no web, or benefit <= 0: unserved): the pass runs on without it
                div = i; self.notes.append('pass %d: the trigger %s is %s' % (S[i]['npass'], S[i]['label'],
                                                                         'gone' if i in gone else 'unserved'))
                break
            if cross is not None and i == cross:
                div = i; self.notes.append('pass %d: the edit moves a piece across the pass end (trace index %d)' % (S[i]['npass'], i))
                break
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
        if os.environ.get('STEP2_REUSE', '1') == '1':
            # a cut web's id can be reused by a later piece of the same name (draw_map const 0#21: cut at the pass-5
            # re-split, the pass-7 piece over b52-91 again): it is cut only if it does not exist after that cut
            cutq = {}
            for i, s in enumerate(self.serves[:div]):
                if S[i]['split']:
                    for w in s['webs']:
                        if not s['left'][w]: cutq[w] = max(cutq.get(w, 0), S[i]['npass'])
            for i, t in enumerate(self.flat[:div]):
                if S[i]['split']:
                    for lb, _, _ in t.get('cuts', ()): cutq[lb] = max(cutq.get(lb, 0), S[i]['npass'])
            cut = {w for w in cut if not any(w in L.passes[k] for k in range(cutq.get(w, 0), min(p, len(L.passes))))}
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
                    x = self._rem(w, p)
                    had = r in x; x.discard(r)
                    if had and not x: starved.append(w)   # this serve took its last register (BACKEND 100: a web already
                                                          # left empty by the model's estimate is not starved again)
                out.append(dict(npass=p, label=lb, reg=r, split=bool(starved), prio=self.prio(lb, p), benefit=ben,
                                starved=starved, avail=av))
                if starved:
                    trig = (lb, starved); break
            if not trig:
                break
            carried = [lb for lb in order if lb not in decided and lb not in trig[1]]
            self._part = p - 1
            pieces = self.cut(trig[1], p, self._class(trig[0]))
            for pc in pieces:
                self._new_piece(pc, p + 1)
            work = carried + [pc['label'] for pc in pieces]
            alive = (alive | {pc['label'] for pc in pieces}) - set(trig[1])
            self.alive = alive
            p += 1
        return out

    def _new_entry(self):
        """the trace index where a priced new web (frontend_deltas) enters: the first serve of the first pass whose
        trigger it outranks (benefit > 0), at the first serve it outranks"""
        S = self.S
        news = [w for w in self.d.get('new', ()) if w.get('prio') is not None and w['benefit'] > 0]
        u = self._unserved_entry()
        if not news: return u
        bypass = collections.defaultdict(list)
        for i, s in enumerate(S): bypass[s['npass']].append(i)
        for p in sorted(bypass):
            idx = bypass[p]
            for w in news:
                pw = self.prio(w['label'], p)
                if pw is None: continue
                for i in idx:
                    pi = self.prio(S[i]['label'], p)
                    if pi is not None and pw > pi: return i if u is None else min(i, u)
        return u

    def _unserved_entry(self):
        """BACKEND 100: a base web the trace never serves (starved and cut first) whose edited priority now outranks
        a pass's trigger before the pass that cuts it: the image serves it whole there (w2c r82 pb: _remainder#57,
        pass-2 priority -22 -> 16, served in pass 9 above tmp600 8). -> the trace index of the first serve of that
        pass it outranks, or None"""
        S, F = self.S, self.F
        served = {s['label'] for s in S}
        dp = self.d.get('dprio', {})
        rank = lambda i: (S[i]['prio'] + dp.get(i, 0), S[i]['key'])
        bypass = collections.defaultdict(list); trig = {}
        for i, s in enumerate(S):
            bypass[s['npass']].append(i)
            if s['split']: trig[s['npass']] = i
        cutp = {}
        for i, sv in enumerate(self.serves):
            if S[i]['split']:
                for w in sv['webs']:
                    if not sv['left'][w]: cutp.setdefault(w, S[i]['npass'])
        best = None
        for (q, l), pr in self.P.items():
            if l in served or '@' in l or l not in cutp: continue
            old = F.base_prio.get((q, l))
            if old is None or pr <= old: continue
            key = self.keyof.get(l.split('#')[0], 0)
            for p in range(max(q, 1), cutp[l] + 1):
                t = trig.get(p)
                if t is None or not (pr, key) > rank(t): continue
                i = next((i for i in bypass[p] if (pr, key) > rank(i)), None)
                if i is not None and (best is None or i < best[0]):
                    best = (i, l, p)
                break
        if best:
            self.notes.append('pass %d: %s (never served in the trace) now outranks %s' % (best[2], best[1], S[best[0]]['label']))
            return best[0]
        return None

    def _crossing(self):
        """the first trace index from which a pass's serving order changes across its pass end: with the edit's
        priorities, a piece served before the trigger now ranks below it (carried to the next pass), or a piece the
        trace served later ranks above the trigger at this pass (served in it). -> index or None"""
        F, S = self.F, self.S
        if not any(self.d['E'].values()) and not self.d['dprio']: return None
        P0 = F.prio_all({})
        def pr(P, lb, p):
            qs = [q for (q, l) in P if l == lb and q <= p] if P is not self.P else [q for q in self._pq.get(lb, []) if q <= p]
            return P[(max(qs), lb)] if qs else None
        if not hasattr(self, '_pq0'):
            self._pq0 = collections.defaultdict(list)
            for (q, l) in P0: self._pq0[l].append(q)
        def pr0(lb, p):
            qs = [q for q in self._pq0.get(lb, []) if q <= p]
            return P0[(max(qs), lb)] if qs else None
        bypass = collections.defaultdict(list)
        for i, s in enumerate(S): bypass[s['npass']].append(i)
        for p in sorted(bypass):
            idx = bypass[p]; t = idx[-1]
            if not S[t]['split']: continue
            lbt = S[t]['label']
            a1, a0 = pr(self.P, lbt, p), pr0(lbt, p)
            if a1 is None or a0 is None: continue
            kt = S[t]['key']
            first = None
            for i in idx[:-1]:
                lb = S[i]['label']; b1, b0 = pr(self.P, lb, p), pr0(lb, p)
                if b1 is None or b0 is None: continue
                if ((b0, S[i]['key']) > (a0, kt)) and not ((b1, S[i]['key']) > (a1, kt)):
                    first = i; break
            later = [j for j in range(t + 1, len(S)) if F.born[j] <= p and S[j]['npass'] > p]
            for j in later:
                lb = S[j]['label']; b1, b0 = pr(self.P, lb, p), pr0(lb, p)
                if b1 is None or b0 is None: continue
                if not ((b0, S[j]['key']) > (a0, kt)) and ((b1, S[j]['key']) > (a1, kt)):
                    k = next((i for i in idx if (pr(self.P, S[i]['label'], p) or -10 ** 9, S[i]['key']) < (b1, S[j]['key'])), t)
                    first = k if first is None else min(first, k)
            if first is not None: return first
        return None

    def _worklist(self, div, p, decided):
        """the undecided pieces alive at pass p: every later serve of the trace born by p, and the webs the trace's
        serves of pass p displaced that it never served (cut at its pass end)"""
        F, S = self.F, self.S
        out = [S[j]['label'] for j in range(div, len(S)) if F.born[j] <= p]
        for s in self.serves[:div + 1]:
            if s['k'] + 1 != p: continue
            out += [w for w in s['webs'] if w not in F.lab2i]
        gl = {S[i]['label'] for i in self.d.get('gone', ())}
        seen = set(); res = []
        for lb in out:
            if lb in seen or lb in decided or lb in gl: continue
            seen.add(lb); res.append(lb)
        return res

    def _class(self, lb):
        A = self.wflags.get(lb, (0, 0))
        return {'eax', 'ecx', 'edx', 'ebx'} if (A[0] & 0x80 and A[1] != 0xd) else set(getattr(self, 'full', REG6))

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
        """lowest score over av. A piece the trace served: its traced score, with each of its notes re-evaluated in the
        predicted state (a noted preference counts while the neighbour is undecided and still has that register, a
        last-register note while that is still its only one) plus neighbours newly down to one register (BACKEND
        100). Otherwise: the neighbours' noted preferences, else their own copy preferences, and 100 * benefit for a
        neighbour with one register left; minus its own preferences."""
        sc = collections.Counter()
        i = self.F.lab2i.get(lb)
        live = {w for w in nb if w not in self.decided and self.benefit(w, p) > 0}
        if i is not None and self.S[i].get('score') is not None and self.S[i]['reg']:
            sc.update(self.S[i]['score'])
            noted_one = set()
            for kind, who, r, v in self.S[i]['nb']:
                sc[r] -= v * (100 if kind == 'one' else 1)
                if kind == 'one': noted_one.add(who)
                if who not in live and not (kind == 'one' and v > 0 and who in nb and who not in self.decided and
                                            os.environ.get('STEP2_NOTEW', '1') == '1'):
                    # STEP2_NOTEW (bf2): a last-register note carries the trace's own weight for the neighbour (v); it
                    # counts while the neighbour is undecided and still down to that register even when the model's
                    # benefit for it is <= 0 (enemy_strategy serve 567, pass 47: tmp17e0#19d's note ('one', const 0#4a,
                    # edx, 4), const 0#4a never served, model benefit -6: the note was dropped and edx taken; the
                    # trace's score edx 400 keeps it off edx, ebx)
                    continue
                aw = self._rem(who, p)
                if kind == 'pref' and r in aw: sc[r] += v
                elif kind == 'one' and aw == {r}: sc[r] += v * 100
            for w in live - noted_one:
                aw = self._rem(w, p)
                if len(aw) == 1: sc[next(iter(aw))] += 100 * self.benefit(w, p)
        else:
            for w in live:
                aw = self._rem(w, p)
                pref = self.F.pref.get(w)
                if not pref:   # no neighbour note in the trace: its own copy preferences (636 / 636 noted neighbour
                    j = self.F.lab2i.get(w)   # preferences of the r93 corpus name a register of the web's own)
                    pref = self.S[j]['own'] if j is not None else {}
                for r, v in pref.items():
                    if r in aw: sc[r] += v
                if len(aw) == 1: sc[next(iter(aw))] += 100 * self.benefit(w, p)
            if i is not None:
                for r, v in self.S[i]['own'].items(): sc[r] -= v
        for r, v in (getattr(self, '_xown', None) or {}).items(): sc[r] -= v   # step2 piece-copy deltas (bf2 r6)
        return min(av, key=lambda r: (sc[r], ORDER.index(r)))

    # -- the cut
    def held(self, b):
        """registers held in block b: the base, plus each decided piece's register in the blocks it is marked busy
        in (the trace's mblocks for a base piece, its blocks for a cut or new piece)"""
        if getattr(self, '_busy_at', None) != len(self.decided) + len(self.reg):
            self._busy = collections.defaultdict(set); self._busy_at = len(self.decided) + len(self.reg)
            for d in self.decided:
                r = self.reg.get(d)
                if not r: continue
                j = self.F.lab2i.get(d)
                bl = self.S[j]['mblocks'] if j is not None and self.S[j].get('mblocks') else self.L.blocks(d, 1 << 20)
                for x in bl: self._busy[x].add(r)
        k = getattr(self, '_part', None)
        if k is not None and os.environ.get('STEP2_BASEAT', '1') == '1' and b in getattr(self, '_basek', {}):
            # STEP2_BASEAT (ef4 r98): the block's own registers as of the traced partition of this pass (else the
            # latest earlier one): a register every partition up to then leaves unexplained is held there even when a
            # later served piece's marks cover the block (veh_draw b89: eax held and unexplained in the partitions
            # of passes 1-6; the pass-13 one is explained by local22b#56 (eax), so the all-partition intersection
            # dropped it and the pass-6 region 2 ran on through b89)
            xs = [x for k_, x in self._basek[b] if k_ <= k]
            if xs:
                bk = set(xs[-1])
                return bk | self._busy.get(b, set())
        return set(self.base.get(b, set())) | self._busy.get(b, set())

    def _blk_by_lab(self):
        """label -> {pass: [(block number, refs)]} over the trace's block records (built once per trace; trefs scanned
        every record per call, 27 ms each on enemy_move's 2900 serves)"""
        ix = _BLKIX.get(id(self.tr))
        if ix is None or ix[0] is not self.tr:
            d = collections.defaultdict(lambda: collections.defaultdict(list))
            for r in self.tr['blocks']:
                q = int(r['npass']); n = int(r['num'])
                for l, xs in r['refs'].items(): d[l][q].append((n, xs))
            ix = _BLKIX[id(self.tr)] = (self.tr, d)
        return ix[1]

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
        return {n: list(xs) for n, xs in self._blk_by_lab().get(lb, {}).get(q, ())}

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

    def _preds(self):
        """block number -> predecessor block numbers (edge-list order), merged over the base's traced partitions"""
        if not hasattr(self, '_predn'):
            parts = partitions(self.col)
            num = {}
            for _, _, steps in parts:
                for st in steps: num[st['b']] = st['num']
            po = pred_order(parts)
            def real(x, seen):
                if x not in num or x in seen: return []
                if num[x] != 65535: return [num[x]]
                seen.add(x)   # a pseudo block on an edge: its own predecessors
                return [y for z in po.get(x, ()) for y in real(z, seen)]
            self._predn = {}
            for r, ps in po.items():
                b = num.get(r)
                if b is None or b == 65535: continue
                got = []
                for x in ps:
                    for y in real(x, set()):
                        if y not in got: got.append(y)
                self._predn.setdefault(b, got)
        return self._predn

    def regions(self, starved, cls):
        """0x107251e5 on the predicted state: the starved webs' blocks in block order, held = held(b); predecessor
        lists from the base's partitions -> {block: region or None}"""
        P = self._preds(); G = self._records()
        live = set().union(*[self.L.blocks(w, self._k) for w in starved])
        blocks = sorted(live - {65535})
        # BACKEND 100: a pseudo block (65535) is several records, each its own node of the partition with its own
        # held set; it is visited just before the first block it leads to and joins (or opens) a region like any
        # block (synch e1 pass 9: pseudo record -> region 10, then b296 joins it, not region 1 through the pseudo
        # block's own predecessors)
        steps = []; added = set()
        key = lambda b: G['rec'].get(b, ('n', b))
        # which pseudo records the partition visits: those the base's partition of the same pass (else the nearest
        # earlier one) visited (Live carries no pseudo-block liveness)
        part = getattr(self, '_part', self._k)   # the trigger's pass - 1 (partitions are indexed so); run() sets it
        ks = [k for k in G['at'] if k <= part]
        kk = max(ks) if ks else None
        pin = G['pseudo_at'].get(kk, set()) if kk is not None and not getattr(self, 'no_pseudo', False) else set()
        AT = G['at'].get(kk, {}) if kk is not None else {}
        if kk is not None and len(G.get('ats', {}).get(kk, ())) > 1 and os.environ.get('STEP2_PARTSEL', '1') == '1':
            # STEP2_PARTSEL (bf2 r4): a pass with two partitions (the byte and the full class) keeps each one's own
            # visit order and held sets; merged, the second's positions overwrote the first's and the order mixed
            # (battle_fight pass 6, tmp23de#33b: the byte partition visits 82, 83, 84, 85, 86 at 81..85, the full one
            # 78..84 at 85..91 without 85; merged, b85 came first, opened its own region and cut _mode#1f6 at [85],
            # the trace keeps #2dc [20 .. 85, 144]). The partition with the most of this part's blocks is used
            recs = [G['rec'].get(b) for b in blocks]
            AT, pin1 = max(G['ats'][kk], key=lambda ap: sum(1 for r in recs if r is not None and r in ap[0]))
            if pin: pin = pin1
        po = lambda r: AT[r]['preds'] if r in AT and AT[r]['preds'] is not None and not getattr(self, 'no_fpreds', False) else G['po'].get(r, ())
        def add_pseudo(root):
            # A visited edge record may itself have a visited edge predecessor.
            # Keep that chain; otherwise a region seen by the native predecessor
            # walk is absent when the child tries to join it. AT restores the
            # compiler's visit order below. Use an explicit stack for cycles.
            todo = [(root, False)]
            while todo:
                r, finish = todo.pop()
                if finish:
                    steps.append(dict(b=r, num=65535, preds=list(po(r)), pseudo=True))
                    continue
                if G['num'].get(r) != 65535 or r in added or r not in pin: continue
                added.add(r)
                todo.append((r, True))
                todo.extend((x, False) for x in reversed(po(r)))
        for b in blocks:
            r = G['rec'].get(b)
            if r is not None:
                for x in po(r):
                    add_pseudo(x)
            if r is not None:
                def real(x, seen):   # a pseudo record outside this partition: its own predecessors (as before)
                    if G['num'].get(x) != 65535 or x in added: return [x]
                    if os.environ.get('STEP2_PSOPAQUE', '1') == '1':
                        # STEP2_PSOPAQUE (em r146): an unvisited pseudo-record predecessor counts as "no region"
                        # instead of resolving to its own predecessors (enemy_move pass 10: the trace has b1574 open
                        # region 17 with no predecessor in a region; the model joined it to region 1 through b128/129).
                        # order_veh 1204/1204, base_build first divergence unchanged at 156
                        return []
                    if x in seen: return []
                    seen.add(x)
                    return [z for y in po(x) for z in real(y, seen)]
                ps = []
                for x in po(r):
                    for y in real(x, set()):
                        if y not in ps: ps.append(y)
                steps.append(dict(b=r, num=b, preds=ps))
            else:
                steps.append(dict(b=('n', b), num=b, preds=[key(y) for y in P.get(b, [])]))
        held_of = lambda st: set(AT[st['b']]['held'] if st['b'] in AT else G['held'].get(st['b'], set())) if st.get('pseudo') else self.held(st['num'])
        if AT:   # visit order: the base partition's own where it has the record (pseudo records sit where it visited them)
            known = [st for st in steps if st['b'] in AT]
            order = sorted(known, key=lambda st: AT[st['b']]['pos'])
            it = iter(order)
            steps = [next(it) if st['b'] in AT else st for st in steps]
        sx = None
        if os.environ.get('STEP2_RGSUCC', '1') == '1':
            sx = collections.defaultdict(list)
            try: sc0 = self.stm_at(part + 1)[1] if hasattr(self, 'stm_at') else {}
            except ValueError: sc0 = {}
            for b_, ys in sc0.items():   # the block's own successor list first (its order), then the edge lists
                for y in ys:
                    if y is not None and y not in sx[b_]: sx[b_].append(y)
            for st in steps:
                for x in (st.get('preds') or ()):
                    if st['b'] not in sx[x]: sx[x].append(st['b'])
            for y, ps in G['po'].items():
                for x in ps:
                    if y not in sx[x]: sx[x].append(y)
        res = region_rule(steps, set(cls), held_of, {}, sx)
        # BACKEND 104.16: the marker step, on block records with this partition's edge lists (a pseudo record is a
        # node of its own); markers on real blocks by number, a marker on a pseudo record as the edges it cuts
        recreg = {st['b']: d[1] for st, d in res if d}
        rp = {st['b']: list(st.get('preds') or po(st['b'])) for st, _ in res}
        rs = collections.defaultdict(list)
        for r, ps in rp.items():
            for x in ps: rs[x].append(r)
        for st, _ in res:   # a visited record's successors outside the partition: from the merged edge lists
            for y, ps in G['po'].items():
                if st['b'] in ps and y not in rs[st['b']]: rs[st['b']].append(y)
        if os.environ.get('STEP2_RSUCC', '1') == '1' and hasattr(self, 'stm_at'):
            # the block's own successor list ([B+0xc], the splitter's block records): a successor no partition record
            # names (the return block) is a foreign neighbour too, so a block that leaves only to it gets its end
            # marker (give_hints pass 9: b10, 14, 19, 23, 67, ... -> the exit block; the traced 0x107255d1 markers;
            # ef r87)
            try: sc_ = self.stm_at(part + 1)[1]
            except ValueError: sc_ = {}
            for st, _ in res:
                for y in sc_.get(st['b'], ()):
                    if y is not None and y not in rs[st['b']]: rs[st['b']].append(y)
        mk = region_markers(recreg, rp, [st['b'] for st, d in res if not d], rs)
        num = lambda r: G['num'].get(r, r[1] if isinstance(r, tuple) else None)
        def reals(r, nxt, seen):
            if num(r) != 65535: return [num(r)]
            if r in seen: return []
            seen.add(r); return [z for y in nxt(r) for z in reals(y, nxt, seen)]
        self._markers = set()
        for kind, r in mk:
            if num(r) is None: continue
            if num(r) != 65535: self._markers.add((kind, num(r))); continue
            ins = reals(r, lambda x: rp.get(x) or po(x), set()) if kind == 'end' else [num(x) for x in (rp.get(r) or po(r))]
            outs = [num(y) for y in rs.get(r, ())] if kind == 'end' else reals(r, lambda x: rs.get(x, ()), set())
            pm = os.environ.get('STEP2_PSEUDOMK', '1') == '1'
            if getattr(self, '_pmk_pred', None) is not None: pm = self._pmk_pred(self, part, kind, r, ins, outs, rp, rs)
            if pm and hasattr(self, 'stm_at') and r in self.stm_at(part + 1)[0]:
                # STEP2_PSEUDOMK (ef2 r90): a marker on a pseudo record stays in that edge block (the partition's
                # records are the statement lists' block records): enemy_strategy pass 19, the traced 0x10725518 /
                # 0x10725570 markers in 65535 blocks; as the edges it cuts, ('edge', 118, 119) put one at b119's start
                # and cut tmp1932#f3's run 115 -> 119. Earlier rejected on aggregate score; retain the physical
                # record and start/end identity now. Flattening loses which side of old reloads the marker cuts.
                self._markers.add(('p' + kind, r)); continue
            for x in ins:
                for y in outs: self._markers.add(('edge', x, y))
        return {st['num']: (d[1] if d else None) for st, d in res if not st.get('pseudo')}

    def _records(self):
        """the base log's block records: num per record, block -> record, each record's predecessor edge list (its `f`
        event; else the order merged from tried sequences), each pseudo record's held set, and per partition index
        (pass - 1) the pseudo records visited and every record's position, held set and edge list (BACKEND 100)"""
        if not hasattr(self, '_recs'):
            parts = partitions(self.col)
            num = {}; held = {}; rec = {}
            for _, _, steps in parts:
                for st in steps:
                    num[st['b']] = st['num']
                    if st['num'] == 65535: held[st['b']] = st['held']
                    else: rec[st['num']] = st['b']
            pseudo_at = collections.defaultdict(set); at = collections.defaultdict(dict)
            ats = collections.defaultdict(list)   # each partition of a pass on its own (pass: [(at, pseudo set)])
            for k, _, steps in parts:
                one = {}; ps1 = set()
                for n, st in enumerate(steps):
                    if st['num'] == 65535: pseudo_at[k].add(st['b']); ps1.add(st['b'])
                    at[k][st['b']] = dict(pos=n, held=st['held'], preds=st.get('preds'))
                    one[st['b']] = dict(pos=n, held=st['held'], preds=st.get('preds'))
                ats[k].append((one, ps1))
            po = pred_order(parts)
            for _, _, steps in parts:   # the block record's own edge list (the `f` event), complete and in edge order
                for st in steps:
                    if st.get('preds') is not None and not getattr(self, 'no_fpreds', False): po[st['b']] = list(st['preds'])
            self._recs = dict(num=num, held=held, rec=rec, po=po, pseudo_at=dict(pseudo_at), at=dict(at), ats=dict(ats))
        return self._recs

    def cut(self, starved, p, trig_cls=None):
        """pieces of the starved webs (BACKEND 61.6, 96): the region partition of their blocks; a web's references
        group by region (a block with no region is a group of its own); a group with fewer than two references (the
        group holding the web's entry load aside) or with definitions only gets no piece, its references go to
        memory"""
        self._k = p - 1
        cls = trig_cls or set(getattr(self, 'full', REG6))
        out = []
        groups_of = {}; markers_of = {}
        byte = [w for w in starved if self._class(w) != set(getattr(self, 'full', REG6))]
        for part in ([byte, [w for w in starved if w not in byte]] if byte else [starved]):
            if not part: continue
            rg = self.regions(part, self._class(part[0]) if part is byte else cls)
            for w in part: groups_of[w] = rg
            # BACKEND 104.16: the partition's markers (region_markers on block numbers; a visited block with no
            # region gets both); an edge x -> y is cut by a marker at x's end or at y's start
            if not getattr(self, 'no_markers', False):
                for w in part: markers_of[w] = set(self._markers)
        for w in starved:
            if not self.L.web(w, p - 1): continue
            rg = groups_of[w]
            tref = self.trefs(w, p)
            d = self.L.web(w, p - 1)[1]
            refb = (set(tref) or {b for b, _, _ in d['refs']}) - {65535}
            groups = collections.OrderedDict()
            for b in sorted(refb):
                g = ('r', rg[b]) if rg.get(b) is not None else ('h', b)
                groups.setdefault(g, []).append(b)
            n = 0; kept = set()
            for g, R in groups.items():
                xs = [x for b in R for x in tref.get(b, ()) if x[2] not in (355, 356)]
                load = any(x[2] in (355, 356) for b in R for x in tref.get(b, ()))
                if not xs: continue
                if not load and len(xs) < 2: continue
                if all(x[1] for x in xs): continue
                live = self.L.blocks(w, p - 1)
                # BACKEND 100: the piece is live through a region block only on a path from one of its reference
                # blocks to another inside the region (synch e1 _this#4f: b2-6, b11, ... not b9-10, b13-18)
                inner = set()
                if g[0] == 'r':
                    inside = {b for b in live if rg.get(b) == g[1]} | set(R)
                    inner = self._between(set(R), inside, markers_of.get(w, ())) - set(R)
                n += 1; kept |= set(R)
                out.append(dict(label='%s@%d.%d' % (w, p, n), parent=w, R=set(R), L=inner,
                                refs=[x for x in d['refs'] if x[0] in R], trefs={b: tref.get(b, []) for b in R}))
            for b in refb - kept:   # references gone to memory: the web no longer counts in that block's n_b
                self._nbdrop[(p, b)] += 1
        return out

    def _between(self, R, inside, markers=()):
        """blocks of `inside` on a path from a block of R to a block of R that stays inside, not crossing an edge a
        region marker cuts (a marker at the source's end or at the target's start; BACKEND 104.16)"""
        P = self._preds()
        succ = collections.defaultdict(set)
        for b, ps in P.items():
            for x in ps: succ[x].add(b)
        def reach(start, nxt):
            seen = set(start); st = list(start)
            while st:
                b = st.pop()
                for y in nxt(b):
                    if y in inside and y not in seen: seen.add(y); st.append(y)
            return seen
        mk = set(markers)
        cut = lambda x, y: ('end', x) in mk or ('start', y) in mk or ('edge', x, y) in mk
        fwd = reach(R, lambda b: [y for y in succ.get(b, ()) if not cut(b, y)])
        bwd = reach(R, lambda b: [x for x in P.get(b, ()) if not cut(x, b)])
        return fwd & bwd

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
            for b in self.F.passes[q]: nb[b['num']] = (b['nb'] + self.d['E'].get(('nb', b['num']), 0) - self._nbdrop[(p - 1, b['num'])], b['f'])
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


def predict(tr, col, base_src, cand_src, last_pass=1 << 20, cross=False):
    """the registers a literal-only candidate gets, from the base compile's trace and resplit collection alone (no
    compile of the candidate). -> dict(edit, offset, div, reg {base label: register or None}, step [Predict serves],
    notes). Pieces the base served before the divergence keep their (delta-replayed) register; the stepped passes
    give the rest by label; a base piece the stepped passes cut or never reach is None (memory) or absent."""
    edit = source_edit(base_src, cand_src)
    if not edit:
        S = tr['served']
        return dict(edit=[], offset=None, div=None, reg={s['label']: s['reg'] for s in S}, by_i={i: s['reg'] for i, s in enumerate(S)},
                    step=[], notes=['no edit'], kept=[])
    off, moves = const_moves(tr, edit, base_src)
    d = edit_deltas(tr, moves)
    r = predict_with(tr, col, d, last_pass, cross)
    r.update(edit=edit, offset=off)
    return r


def predict_frontend(tr, col, base_src, cand_src, cand_tr, last_pass=1 << 20, cross=False):
    """any edit: the deltas from the candidate's first weight pass (frontend_deltas; only its pass-1 block states are
    read from cand_tr), then the same replay and stepping as predict()"""
    d = frontend_deltas(tr, cand_tr, base_src, cand_src)
    r = predict_with(tr, col, d, last_pass, cross)
    r.update(edit='frontend', offset=d['offsets'])
    return r


def predict_with(tr, col, d, last_pass=1 << 20, cross=False):
    Pr = Predict(tr, col, d); Pr.cross = cross
    step = Pr.run(last_pass)
    S = tr['served']
    div = getattr(Pr, 'div', None)
    # by serving index of the base (labels repeat: ids are recycled across re-splits)
    by_i = {i: Pr.regof(i) for i in range(len(S) if div is None else div)}
    stepped = {o['label']: o['reg'] for o in step}
    kept = []
    for i in range(len(by_i), len(S)):
        if S[i]['label'] in stepped: by_i[i] = stepped[S[i]['label']]
        else: by_i[i] = S[i]['reg']; kept.append(S[i]['label'])   # never reached by the stepped passes: kept
    reg = {}
    for i in range(len(S)): reg.setdefault(S[i]['label'], by_i[i])
    for o in step: reg.setdefault(o['label'], o['reg'])
    for i in d.get('gone', ()):
        if i < len(by_i): by_i[i] = None
    return dict(div=div, reg=reg, by_i=by_i, step=step, notes=Pr.notes, deltas=d, kept=kept)


def _symbol(src, addr):
    import re
    a = int(addr, 16)
    for l in open(src, errors='replace'):
        m = re.search(r'ORIGINAL:\s+0x([0-9A-Fa-f]+)\s+(\S+)', l)
        if m and int(m.group(1), 16) == a: return m.group(2)
    raise SystemExit('predict: no ORIGINAL annotation for %s in %s' % (addr, src))


def cmd_predict(a):
    """passmodel.py predict UNIT ADDR CAND.cpp --trace TR --log LOG [--base-src SRC] [--votes RI.json]"""
    import json, resplit
    base_src = a.base_src or os.path.join(MAIN, a.unit)
    sym = _symbol(base_src, a.addr)
    T = a.trace
    if os.path.isdir(T): T = os.path.join(T, a.unit.replace('/', '__') + '.pkl')
    tr = pickle.load(open(T, 'rb'))[sym]
    col = pickle.load(open(a.log, 'rb')) if a.log.endswith('.pkl') else resplit.collect(a.log, order=True)
    if a.cand_trace:
        CT = a.cand_trace
        if os.path.isdir(CT): CT = os.path.join(CT, a.unit.replace('/', '__') + '.pkl')
        r = predict_frontend(tr, col, base_src, a.cand, pickle.load(open(CT, 'rb'))[sym], a.last_pass, cross=a.cross)
        what = 'front-end deltas (%d block edits, %d webs gone)' % (len(r['deltas']['E']), len(r['deltas']['gone']))
    else:
        try:
            r = predict(tr, col, base_src, a.cand, a.last_pass, cross=a.cross)
        except ValueError as e:
            raise SystemExit('predict: %s (only literal-only edits are predicted without --cand-trace)' % e)
        what = '%d literal change(s)' % len(r['edit'])
    S = tr['served']
    print('predict %s %s: %s at line offset %s; first changed pass end: %s' % (
        a.unit, a.addr, what, r['offset'],
        'none (the base trace\'s pass ends hold)' if r['div'] is None else 'trace index %d (%s, pass %d)' % (
            r['div'], S[r['div']]['label'], S[r['div']]['npass'])))
    for n in r['notes']: print('  note:', n)
    changed = [(s['label'], s['reg'], r['by_i'][i]) for i, s in enumerate(S) if r['by_i'][i] != s['reg']]
    print('  %d base pieces change register:' % len(changed))
    for lb, x, y in changed[:a.show]: print('    %-28s %-5s -> %s' % (lb, x, y))
    for o in r['step']:
        if o['label'] not in {s['label'] for s in S}:
            print('    %-34s pass %d -> %s%s' % (('cut piece ' if '@' in o['label'] else 'unserved in base ') + o['label'], o['npass'], o['reg'], ' (split)' if o['split'] else ''))
    if r.get('kept'): print('  %d base pieces after the last predicted pass end keep the base register' % len(r['kept']))
    out = dict(unit=a.unit, addr=a.addr, edit=r['edit'], div=r['div'], reg=r['reg'], changed=changed)
    if a.votes:
        V = json.load(open(a.votes))
        if 'votes' not in V: raise SystemExit('predict: %s has no per-piece votes (rerun reginverse.py --json, w1 r98 on)' % a.votes)
        c = collections.Counter(); moved = []
        for v in V['votes']:
            if v['img_mem'] or v['n'] < a.min_votes or v['n'] * 2 <= v['total']: continue
            lb = v['label']; i = v['i']
            if not (0 <= i < len(S) and S[i]['label'] == lb): c['unpredicted'] += 1; continue
            p = r['by_i'][i]
            c['voted'] += 1
            c['base_agree'] += v['ours'] == v['img']; c['pred_agree'] += p == v['img']
            if (v['ours'] == v['img']) != (p == v['img']): moved.append((lb, v['ours'], p, v['img']))
        print('  image votes: %d voted pieces; base agrees on %d, the prediction on %d (%d not predicted)' % (
            c['voted'], c['base_agree'], c['pred_agree'], c['unpredicted']))
        for lb, x, y, z in moved: print('    %s %-26s base %-4s predicted %-4s image %s' % ('+' if y == z else '-', lb, x, y, z))
        out['votes'] = dict(c); out['moved'] = moved
    if a.json: json.dump(out, open(a.json, 'w'), indent=1, default=str)


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    r = sp.add_parser('replay'); r.add_argument('trace'); r.add_argument('--only'); r.add_argument('--show', type=int, default=10)
    d = sp.add_parser('dump'); d.add_argument('trace'); d.add_argument('sym'); d.add_argument('--what', choices=('pieces', 'memory'), default='pieces')
    g = sp.add_parser('regions'); g.add_argument('trace'); g.add_argument('sym'); g.add_argument('log'); g.add_argument('--show', type=int, default=8); g.add_argument('--dump', type=lambda s: {int(x) for x in s.split(',')}, default=set(), help='K[,K]: print these partitions (pass index = weight pass - 1) as modelled regions')
    q = sp.add_parser('predict', help='registers of a literal-only candidate from the base trace, no compile')
    q.add_argument('unit'); q.add_argument('addr'); q.add_argument('cand')
    q.add_argument('--trace', required=True, help='tracecorpus pickle (or its directory) of the base source')
    q.add_argument('--log', required=True, help='the base\'s resplit log (reginverse.py --resplit), or a collect(order=True) pickle')
    q.add_argument('--base-src', help='the traced base source (default: main\'s UNIT)')
    q.add_argument('--votes', help='reginverse.py --json of the base: compare with the image\'s register votes')
    q.add_argument('--min-votes', type=int, default=2); q.add_argument('--last-pass', type=int, default=1 << 20)
    q.add_argument('--show', type=int, default=40); q.add_argument('--json')
    q.add_argument('--cand-trace', help='tracecorpus pickle (or directory) of the candidate: any edit, from its first weight pass (BACKEND 99)')
    q.add_argument('--cross', action='store_true', help='also start stepping where the edit moves a piece across a pass end (finds the first change; the stepping after it is not yet accurate, BACKEND 96)')
    a = ap.parse_args()
    if a.cmd == 'predict':
        cmd_predict(a)
    elif a.cmd == 'replay':
        cmd_replay(a)
    elif a.cmd == 'dump':
        cmd_dump(a)
    elif a.cmd == 'regions':
        cmd_regions(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
