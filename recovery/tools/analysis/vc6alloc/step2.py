#!/usr/bin/env python3
"""step2.py: passmodel step 2 for functions whose re-splits do not go through the region partition (g1 r001,
BACKEND 108.1): the pass ends the trigger's own range walk makes, and the pieces the per-web placer and the walk
markers cut a web into.

Predict (passmodel) steps the allocator after a divergence with one pass-end rule (a serve that starves a web) and one
cut rule (the region partition, 0x107251e5). Two other mechanisms end passes and cut webs, and in small functions they
are most of them:

  walk split   the colouring range walk of the piece being served (0x107159af) computes, at every tuple of its
               range, demand = live registers and candidates + max(register uses, definitions). At exactly the class
               register count (6) it takes the split path 0x1071630b: unless the tuple's flag +0x12 & 1 is set, it
               builds a split marker (0x10724e7c) right after the tuple carrying (the tuple's operand webs - the set
               passed in) | the constants it defines, sets the flag, and, when a marker was made, asks for the re-split
               ([piece+0x18] |= 0x40000): the pass ends with this serve even when no web is starved. The flag is set
               whether or not a marker was made, so each such tuple splits at most once per compile.
  per-web cut  with fewer than 3 starved webs in a class, or a function under 100 blocks, the starved webs get the
               per-web placer's markers (passmodel.perweb_rule, BACKEND 102.18) instead of regions.
  pieces       the splitter (0x10723db6) and the piece builder (passmodel.run_start, BACKEND 102.27) turn the
               markers into pieces: a web's references group by the run they fall in.

Inputs: a tracecorpus pickle entry (tr) and an s2 pickle: pwlog.py's statement records plus the range walk's
end-of-tuple gate records (aG, 0x16151), made by `step2.py trace` in one compile; since g1d r1 also each pick's flags
(`pflags`), each re-split's batch (`batches`) and the worklist insertions (`ins`): the worklist state at a divergence
(older pickles: .opensmacx/work/g1d/r1/addpf.py adds them from the log).

    uv run python step2.py trace LANE UNIT 0xADDR TAG [--src ALT.cpp]   -> l<LANE>/trace/TAG.s2.pkl
    uv run python step2.py check TR.pkl S2.pkl [--from P]              stepping with no edit from the first serve
                                                                        of pass P against the trace's own pieces
    uv run python step2.py walks S2.pkl                                  calibration: walk split points vs pass ends

The model's inputs that are still the trace's: the demand-6 tuples (a changed function can have others), the
statement lists and block entry sets of the nearest traced re-split, and old markers. A predicted piece that the trace
never had carries no old marker.
"""
import sys, os, collections, pickle, argparse, json, re
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import passmodel
from passmodel import Predict, perweb_rule, run_start, ORDER, REG6

REGN = {1: 'eax', 2: 'ecx', 3: 'edx', 4: 'ebx', 5: 'esp', 6: 'ebp', 7: 'esi', 8: 'edi'}


def bare_rule(wid, cls, order, stm, T0, regof, flags=0):
    """STEP2_BARERULE (px r15): 0x1074d2e5, read from C2REAL.DLL. The region partition (0x107251e5, at 0x107252d7)
    calls it for each starved web on a block where no register is free throughout (class - [b+0x4c] empty). Per block:
    T = [b+0x24] (taken at entry), F = class - T. Per statement with b9 & 1: a use of the web (not in a 0x164 store)
    with F empty gets a marker before it (0x10724c87 on the previous tuple; [b+0x18] |= 0x40000) and F = class - T;
    a web source with a register and the last-use flag (fl 0x1000, not 0x80) leaves T; a hard register source of
    width 3 with that flag leaves T, of another width leaves F; a call ([+0x12] & 2, web [+6] & 2 clear) keeps
    only [0x107ac190] in F; a destination register leaves F and joins T (a hard one of width 3 only); a clobber set
    (kind 0xa) leaves F; a full definition of the web (not a 0x163 reload) restarts F = class - T. Unlike the per-web
    placer it starts with F full, never ends the walk and makes no call or block-end markers (base_build pass 31,
    b36: const 0#aa's uses 34-46 keep a register; the call at 55 and the stores after it leave none, so the marker
    goes before the use at 67, giving the trace's const 0#d8 / const 0#b9). -> [('pm1', block, tuple)]"""
    cls = set(cls); out = []
    for b in order:
        T = set(T0.get(b, ())); F = cls - T
        for st in stm.get(b, ()):
            if not st['b9'] & 1: continue
            if st['op'] != 0x164 and any(o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid for o in st['src']):
                if not F:
                    out.append(('pm1', b, st['t'])); F = cls - T
            for o in st['src']:
                if o['kind'] != 1: continue
                r = regof(o); last = o['fl'] & 0x1000 and not o['fl'] & 0x80
                if o['ck'] == 2:
                    if r and last: T.discard(r)
                elif o['ck'] == 1 and r:
                    if o['width'] != 3: F.discard(r)
                    elif last: T.discard(r)
            if st['b12'] & 2 and not flags & 2:
                F -= passmodel.CALLER_SAVED
            for o in st['dst']:
                if o['kind'] == 1:
                    r = regof(o)
                    if r and o['ck'] in (1, 2):
                        F.discard(r)
                        if o['ck'] == 2 or o['width'] == 3: T.add(r)
                elif o['kind'] == 0xa:
                    F -= set(o['set'] or ())
            if st['op'] != 0x163:
                for o in st['dst']:
                    if o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid:
                        if o['fl'] & 0xf: break
                        F = cls - T
    return out
SYN0 = 0x7ff00000


def T_label_id(lb):
    """the hex id of a trace label name#id[~generation] (vc6trace.label_id; STEP2_GENLAB)"""
    return int(lb.rsplit('#', 1)[1].split('~', 1)[0], 16)


def name_of(lb):
    return lb.split('#', 1)[0]


def is_cut(lb):
    """a predicted piece label (web@pass.n); global symbols carry '@' too (?DiploFriction@@3HA#b1)"""
    return '@' in lb.rsplit('#', 1)[-1]


def has(st, w):
    return any(k is not None and bits is not None and k == w & ~0x1f and bits >> (w & 0x1f) & 1 for k, bits in st['mk'] or ())


class _TaggedStm(dict):
    """the statement lists with every operand tagged with its tuple (`_t`), built per block when the placer reads it
    (perweb_rule / perweb_liveness use .get): copying every block for every starved web was most of cut2's own time"""
    def __init__(self, sm):
        super().__init__(); self._sm = sm
    def _mk(self, b):
        sts = self._sm[b]
        v = [dict(st, src=[dict(o, _t=st['t']) for o in st['src']], dst=[dict(o, _t=st['t']) for o in st['dst']]) for st in sts]
        dict.__setitem__(self, b, v); return v
    def __getitem__(self, b):
        return dict.__getitem__(self, b) if dict.__contains__(self, b) else self._mk(b)
    def get(self, b, d=None):
        if dict.__contains__(self, b): return dict.__getitem__(self, b)
        return self._mk(b) if b in self._sm else d
    def __contains__(self, b): return b in self._sm
    def __iter__(self): return iter(self._sm)
    def __len__(self): return len(self._sm)
    def keys(self): return self._sm.keys()
    def items(self): return ((b, self[b]) for b in self._sm)
    def values(self): return (self[b] for b in self._sm)


def outside_reference_blocks(wid, own, statements, order, numbers):
    """References outside the current re-split's recorded block domain."""
    excluded = []
    for block in order:
        if block in own:
            continue
        references = sum(
            any(operand.get('ck') == 2 and operand.get('cid') == wid
                for operand in statement['src'] + statement['dst'])
            for statement in statements.get(block, ())
        )
        if references:
            excluded.append(dict(block=numbers[block], pointer=block, references=references))
    return excluded


class Step2(Predict):
    def __init__(self, tr, s2, deltas=None, traced_carry=False):
        super().__init__(tr, s2['col'], deltas)
        self.s2 = s2
        self._fwd = set()   # STEP2_WALKFWD: candidates a walk forwarded away
        self.traced_carry = traced_carry
        # deltasearch `split` deltas (BACKEND 116) as [(label, R blocks, worklist P or None)]: the web is cut at R's
        # boundary when the stepping starts; P None makes the R pieces memory (benefit <= 0), any other P leaves their
        # order to the stepping (their own priority)
        self.dsplit = list((deltas or {}).get('split', ()))
        # deltasearch `block` (R taken from the piece by a value the trace lacks: an added reference / holder) and
        # `unnote` (a neighbour note, or with deltasearch.OWN + R the piece's own copy preference, gone: a copy
        # removed) as (label, R) / (label, who); ef r87, the IL-edit kinds of the step-2 inverse
        self.dblock = collections.defaultdict(set); self.dunnote = collections.defaultdict(set)
        for lb, r in (deltas or {}).get('block', ()): self.dblock[lb].add(r)
        for lb, who in (deltas or {}).get('unnote', ()): self.dunnote[lb].add(who)
        # piece-target copy deltas (bf2 r6, solve --piece with the 'copy' kind): (web label, blocks R, register): every
        # stepped piece of the web (its label or a cut of it) whose blocks meet R gains an own copy preference for the
        # register at its pick (an added copy, as the '@copy:' unnote of a trace piece)
        self.dpcopy = list((deltas or {}).get('pcopy', ()))
        self._force = {}
        self.nblocks = len({int(b['num']) for b in tr['blocks']} - {65535})
        self.flat = [t for sv in s2['col'][1] for t in sv]
        # the range walk's demand = regs tuples, and per serve the tuples its walk visited
        self.D = {}          # tuple -> the first trace serve whose walk found demand = regs there
        self.G = {}          # tuple -> that gate's ([esp+14], [esp+28]) counters (the split path's extra-web test)
        self.G60 = {}        # tuple -> that gate's [esp+60] (the scan's register-less source count, constants in; ef2 r90)
        self.visit = collections.defaultdict(list)
        for g in s2['gates']:
            self.visit[g['serve']].append(g)
            if g['demand'] == g['regs']:
                self.D.setdefault(g['t'], g['serve'])
                if 'c28' in g: self.G.setdefault(g['t'], (g['c14'], g['c28']))
                if g.get('c60') is not None: self.G60.setdefault(g['t'], g['c60'])
        self.flagged = set()
        self._ins = {}       # label -> (insertion batch, place in it) for the tie order (_tieid)
        if os.environ.get('STEP2_PSEUDOPRED', '0') == '1':
            # Legacy selective preservation. The default keeps every available
            # pseudo record's start/end identity instead of flattening its edges.
            # STEP2_PSEUDOPRED (px r16): a region marker on a pseudo record whose edge list names another pseudo record
            # (ins / outs 65535) stays in that record (Predict.regions' STEP2_PSEUDOMK, for this case only). As edges
            # it became ('edge', 65535, Y), and the cut put it into every edge block that leads to Y: base_build pass
            # 70, the start marker of 0x1912e10 (preds 0x12bfba8, a pseudo record, and b1871; region 46, b1873 45)
            # also cut the edge blocks from b1870 and b1869 (region 45, no marker in the trace), so const 0#2eb's use
            # at b1870 left the trace's piece const 0#305 [1870, 1873..1883]
            def pmk(self_, part, kind, r, ins, outs, rp, rs):
                e = set(ins if kind == 'start' else outs)
                v = os.environ.get('STEP2_PSEUDOPRED_V', 'mixed')
                if v == 'any': return 65535 in ins or 65535 in outs
                if v == 'start': return kind == 'start' and 65535 in ins
                # (and only where the edges were made: a record with no successor or no predecessor got none;
                # setup_player pass 1, 0xeef4e8: start marker, no successor list, ins {65535, 263, 264})
                return 65535 in e and len(e) > 1 and bool(ins) and bool(outs)
            self._pmk_pred = pmk
        if os.environ.get('STEP2_CLSNOTE', '1') == '1':
            # a web's initial set (passmodel.conflicts) is its set after its first commit plus that serve's register;
            # when the same serve noted the web down to one other register ('one' note), the web never had the serve's
            # register: give_hints _cursor_y#127, born at the pass-1 cut, first committed at serve 34 (_y#54 ebx, left
            # {edi}) with the note ('one', _cursor_y#127, edi): its set was {edi}, not {ebx, edi}; with ebx the model
            # gave _y#54 edi (ef r87)
            first = {}
            for i, sv in enumerate(self.serves):
                for w in sv['webs']: first.setdefault(w, i)
            for i, s in enumerate(self.S):
                if i >= len(self.serves): break
                for kind, who, r, v in s.get('nb') or ():
                    if kind == 'one' and first.get(who) == i and r != self.serves[i]['reg'] and r in self.cls.get(who, ()):
                        self.cls[who] = {r}
        self.tconf = set(); self.tlabels = set()
        for k_, sv in enumerate(self.serves):
            a_ = sv['label']; self.tlabels.add(a_)
            for w in sv['webs']:
                self.tconf.add((a_, w)); self.tconf.add((w, a_)); self.tlabels.add(w)
        self._unseen_on = os.environ.get('STEP2_UNSEEN', '1') == '1'
        for i, dv in (deltas or {}).get('dprio', {}).items():   # a priority delta moves the piece in every worklist
            lb = self.S[i]['label']
            for k in [k for k in self.P if k[1] == lb]: self.P[k] += dv
        # the trace's pieces by (name, reference blocks at their first weighting, that weighting): a predicted piece
        # equal to one keeps its label (and so the trace's per-serve data: notes, walk, available set)
        self._tw = {}
        self._twalt = collections.defaultdict(list)   # every trace piece per twin key (STEP2_TWALT)
        self._reborn = {}
        rb =collections.defaultdict(set)
        for b in tr['blocks']:
            for lb, xs in b['refs'].items():
                if any(x[2] not in (355, 356) for x in xs): rb[(int(b['npass']), lb)].add(int(b['num']))
        firstq = {}
        for (q, lb) in rb:
            if q < firstq.get(lb, 1 << 30): firstq[lb] = q
        tws = os.environ.get('STEP2_TWSERVED', '1') == '1'
        served = {x['label'] for x in self.S} if tws else ()
        for lb, q in firstq.items():
            key = (name_of(lb), frozenset(rb[(q, lb)]) - {65535}, q)
            # STEP2_TWSERVED (ef3 r93): two trace pieces with the same name, blocks and first weighting (generations
            # of one candidate) are told apart by which one the trace serves (NetSessionPickerWin::initialize pass 4:
            # local1c5#4 and local1c5#2b both [9]; only #2b is served, at pass 5)
            if tws and key in self._tw and self._tw[key] not in served and lb in served: self._tw[key] = lb
            self._tw.setdefault(key, lb)
            self._twalt[key].append(lb)
        self._cutk = collections.defaultdict(list)   # label -> the trace serves whose re-split batch cuts it
        for k_, labs in s2.get('batches', ()):
            for x in labs: self._cutk[x].append(k_)
        self._reuse = set()
        # ef3 r93: with generation-qualified trace labels (STEP2_GENLAB, vc6trace.label) a reused id is a label of its
        # own (name#id~n), so REUSECUT / REUSEQ never fire on such traces (suite identical with them on or off); they
        # stay for traces made without generations. Default 0 (=2 was ef2's default)
        REUSECUT = os.environ.get('STEP2_REUSECUT', '0')
        if REUSECUT == '1':
            # STEP2_REUSECUT (ef2 r90): a label the trace cuts (s2 batches) and that has references again at a later
            # pass names a new piece there (the compiler reuses the cut web's id): its first reference set after the
            # cut is a twin key, and the label is free again for it (diplomacy_check ?DiploScratchFA3C#148: [14] at
            # pass 4, cut by the pass-4 split; [210, 214, 215, 221] at pass 13). The renamed piece drops the old web's
            # _rem / xcls / reg state. Full suite 2591 -> 2576: give_hints prefix 112 -> 147 (219 -> 230), dc 222 -> 230,
            # but order_veh 526 -> 508, enemy_strategy 457 -> 445, pixel_to_tile prefix 50 -> 25 (pass-end extras: F.lab2i
            # maps a label to one serve, and tconf / tlabels / S are label-keyed too: pixel_to_tile const 0#22 [3, 4]
            # (reborn at pass 7) inherits the old [28..37] web's trace data and is starved at serve 25. Pointing
            # lab2i at the reborn serve and keeping only the new web's commit conflict pairs change nothing. Needs generation-qualified labels in the trace data
            # (name#id~n after a cut)): off by default
            Sp = [x['npass'] for x in tr['served']]
            qs = collections.defaultdict(list)
            for (q, lb) in rb: qs[lb].append(q)
            for lb, xs in qs.items():
                cq = sorted(Sp[k_] for k_ in self._cutk.get(lb, ()) if k_ < len(Sp))
                xs.sort()
                for c in cq:
                    nx = next((q for q in xs if q > c), None)
                    if nx is None: continue
                    key = (name_of(lb), frozenset(rb[(nx, lb)]) - {65535}, nx)
                    if key not in self._tw: self._tw[key] = lb; self._reuse.add((lb, nx))
        if REUSECUT == '2':
            # STEP2_REUSECUT=2 (default, ef2 r90): any label whose reference set at a later weighting is disjoint from
            # its previous one is a reused id (draw_map const 0#14: [19] at pass 5, [10, 28, 30] at pass 6, no traced
            # cut). Full suite 2591 -> 2615 (dc 222 -> 232, es 457 -> 467, draw_map prefix 82 -> 98), no function's
            # final drops, but pixel_to_tile's prefix 50 -> 25 (final 32/32 kept): its reborn const 0#22 still reads
            # the old web's label-keyed trace data. =1: reuse after a traced cut only (2591 -> 2576); =0: off
            qs = collections.defaultdict(list)
            for (q, lb) in rb: qs[lb].append(q)
            for lb, xs in qs.items():
                xs.sort()
                for a_, b_ in zip(xs, xs[1:]):
                    Ra, Rb = rb[(a_, lb)] - {65535}, rb[(b_, lb)] - {65535}
                    if Rb and not (Ra & Rb):
                        key = (name_of(lb), frozenset(Rb), b_)
                        if key not in self._tw: self._tw[key] = lb; self._reuse.add((lb, b_))
        if os.environ.get('STEP2_REBORN2', '0') == '1':
            # a reused id (the label of a web the trace cut, given to a new piece of the same name): its reference set
            # at the first weighting after the change is a trace piece too (draw_map _draw_type#2a [96,117] at pass 17,
            # const 0#8 [79,82,85] at pass 8). Refuted (g1d r1): draw_map 650 -> 621, diplomacy_check -16; off by default
            qs = collections.defaultdict(list)
            for (q, lb) in rb: qs[lb].append(q)
            for lb, xs in qs.items():
                xs.sort()
                for a_, b_ in zip(xs, xs[1:]):
                    Ra, Rb = rb[(a_, lb)] - {65535}, rb[(b_, lb)] - {65535}
                    if Rb and Ra != Rb: self._tw.setdefault((name_of(lb), frozenset(Rb), b_), lb)
        if os.environ.get('STEP2_REBIRTH', '0') == '1':
            # a web id the compiler frees is reused by a later piece of the same name (draw_map const 0#9: [59,60] at
            # pass 1, [92..117] at pass 2): a reference set disjoint from the label's previous one is a new piece
            qs = collections.defaultdict(list)
            for (q, lb) in rb: qs[lb].append(q)
            for lb, xs in qs.items():
                xs.sort()
                for a_, b_ in zip(xs, xs[1:]):
                    Ra, Rb = rb[(a_, lb)] - {65535}, rb[(b_, lb)] - {65535}
                    if Rb and not (Ra & Rb):
                        self._tw.setdefault((name_of(lb), frozenset(Rb), b_), lb)
                        self._reborn[lb, b_] = True
        self._ptrefs = {}
        self._made = {}      # predicted piece label -> dict(parent, R, L, tuples)
        # the marker post-pass (0x10724f3c, BACKEND 114): the trace's own operand transforms (tuple -> web names; the
        # statement records after one show the operand as memory) and the model's (web, tuple) references gone to memory
        self.xf = collections.defaultdict(list)
        for x in s2.get('xf', ()): self.xf[x['t']].append(name_of(x['web']))
        self._mem = set()
        self.postpass_on = os.environ.get('STEP2_POSTPASS', '1') == '1'
        self.events = []     # (pass, kind, detail) of the stepping
        self._edge_birth = {}
        for edge in s2.get('edge', ()):
            if edge['bnum'] == 65535:
                block, birth = edge['block'], edge['npass']
                self._edge_birth[block] = min(self._edge_birth.get(block, birth), birth)
        # the trace's pick flags ([cand+4]: +6 & 1 = an edge reload 0x10711a56 put in for the web, +7 = its 0x164
        # stores and flagged uses; 0x1071431d), per label with the pass of the pick (s2['pflags'], g1d addpf.py)
        self.pf = collections.defaultdict(list)
        for i, (lb, f) in enumerate(s2.get('pflags', ())):
            if i < len(self.S) and self.S[i]['label'] == lb: self.pf[lb].append((self.S[i]['npass'], f))
        self._edge = set()   # predicted pieces with an edge reload (run_start 'edge' starts)
        self._remn = {}
        # the range walk's byte path (STEP2_BYTEPATH, ef2 r90; 0x10716494..0x1071653a, 0x1074cf61): per trace serve its
        # walk's byte events (s2['byte']: bR the walked piece's class cut to XBYTE, bW another live web's, bC a byte
        # marker after the tuple, bM the webs it carries). xcls: webs whose class the byte path cut (for good); b2:
        # tuples with flag +0x12 & 2 (the post-pass transforms only a tuple whose flag byte is exactly 1)
        self.byev = collections.defaultdict(list)
        for x in s2.get('byte', ()): self.byev[x['serve']].append(x)
        self.bypath = os.environ.get('STEP2_BYTEPATH', '1') == '1' and 'byte' in s2
        self.xcls = {}; self.b2 = set()

    # -- inputs from the nearest traced re-split
    def _split_snapshots(self):
        if not hasattr(self, '_ss'):
            snapshots = self.s2.get('split_snapshots')
            if snapshots:
                self._ss = [s for s in snapshots if s['stm']]
            else:
                # Legacy logs attach snapshots to the most recent pick. They
                # cannot separate re-splits with no intervening pick.
                self._ss = [dict(s, npass=s['k'] + 1, serve=si,
                                 markers={m[3] for m in self.flat[si].get('mk', ())})
                            for si, s in enumerate(self.s2['serves']) if s['stm']]
        return self._ss

    def stm_at(self, p):
        """statement lists, successors, list order and entry sets at the re-split that ends pass p: the trace's
        re-split of pass p (else the nearest earlier, else later one), without the markers that re-split made; blocks
        it did not walk come from the other re-splits (latest at or before p first)"""
        if getattr(self, '_stm_p', None) == p: return self._stm
        memo = getattr(self, '_stm_memo', None)
        if memo is None: memo = self._stm_memo = {}
        if p in memo and os.environ.get('STEP2_STMMEMO', '1') == '1':
            # STEP2_STMMEMO (px r13): the records of pass p are a function of p; keep each pass's (and its derived
            # caches' identity) instead of rebuilding when the stepping alternates between passes
            self._stm, self._stm_own, self._bof, self._succ_live, self._stm_sources = memo[p]; self._stm_p = p
            return self._stm
        ss = self._split_snapshots()
        if not ss: raise ValueError('step2: the s2 pickle has no statement records')
        own = [s for s in ss if s['npass'] == p]
        rank = sorted(ss, key=lambda s: (0 if s['npass'] == p else 1 if s['npass'] < p else 2,
                                         -s['npass'] if s['npass'] <= p else s['npass']))
        stm = {}; succ = {}; order = []; T0 = {}; num = {}
        mine = set(); srcs = {}; provenance = {}
        for s in own:
            mine |= s['markers']
        first = True
        for s in rank:
            q, si = s['npass'], s['serve']
            drop = s['markers'] if q >= p else set()
            for b, ptr, T, sc in s['blocks']:
                if ptr in stm: continue
                # Fallback snapshots can come from later passes. A recorded
                # edge creation bounds when its block can enter the graph.
                if b == 65535 and self._edge_birth.get(ptr, p) > p:
                    continue
                if not first and ptr not in stm and b != 65535:
                    pass
                sts = [x for x in s['stm'].get((b, ptr), []) if x['t'] not in drop and x['t'] not in mine]
                if os.environ.get('STEP2_DEDUP', '1') == '1':
                    # the splitter walks a block once per batch bit (0x10723db6) and the records append each walk: a
                    # block's statements can be there twice (dc 854 / 5606, bf 4975 / 18793 block records). One copy:
                    # a marker put after a tuple marked only its first copy, so the second copy's uses made a piece
                    # (diplomacy_check pass 2: _faction_morale#2a@2.1 [142], the walk markers between its two uses)
                    seen_ = set(); u_ = []
                    for x in sts:
                        if x['t'] in seen_: continue
                        seen_.add(x['t']); u_.append(x)
                    sts = u_
                stm[ptr] = sts; succ[ptr] = list(sc); T0[ptr] = set(T); num[ptr] = b; srcs[ptr] = si
                provenance[ptr] = dict(npass=q, serve=si)
                if first: order.append(ptr)
            if first: self._stm_own = set(order) if q == p else None
            first = False
        # blocks only other re-splits walked: after the chosen one's list, in block order
        rest = sorted((p_ for p_ in stm if p_ not in order), key=lambda x: (num[x], x))
        order += rest
        esp = os.environ.get('STEP2_EDGESPLICE', 'live'); succ0 = succ
        if esp in ('1', 'live'):
            # STEP2_EDGESPLICE (px r14): a block whose record comes from a re-split before a cut that put an edge
            # block on one of its exits still lists the old successor. Each edge record of a cut that ended before
            # pass p (block = the new edge block, succ = the exit's source block number, pred = its destination)
            # re-points that exit to the new block when another re-split's records have it (base_build pass 29:
            # b2020's record is from pass 14; the pass-24 cut's edge block 20779760, on the b2020 -> 20761032 exit,
            # reloads const 0#3da~1, so the piece is not live out of b2020 and tmp304f#2d4's walk makes no marker)
            # 'live' (default) re-points only the liveness of web_live / _live_maybe: fid7 0.8835 -> 0.8846, PREFIX
            # 4131 -> 4139, tour prefix 42 -> 50 (158 -> 167), no function lower. '1' re-points every
            # consumer (the piece builder and placers too): 0.8868, PREFIX 4265, base_build 609 -> 618, order_veh
            # 527 -> 550, but consider_designs 310 -> 298, spot_all 323 -> 320. STEP2_EDGESPLICE=0 restores
            succ = {k: list(v) for k, v in succ.items()}
            for e in sorted(self.s2['edge'], key=lambda e: e['seq']):
                if e['npass'] >= p or e['bnum'] != 65535: continue
                nb_, dst = e['block'], e['pred']
                if nb_ not in stm or dst == nb_: continue
                for ptr in order:
                    if num[ptr] != e['succ'] or ptr == nb_: continue
                    if os.environ.get('STEP2_EDGESPLICE_AGE', '1') == '1' and srcs.get(ptr, -1) > e['serve']: continue
                    sc_ = succ.get(ptr, [])
                    if dst in sc_ and nb_ not in sc_:
                        sc_[sc_.index(dst)] = nb_
                        if dst not in succ.get(nb_, ()): succ[nb_] = [dst]
            self._succ_live = None
            if esp == 'live': self._succ_live = succ; succ = succ0
        else: self._succ_live = None
        self._stm_p = p
        self._stm = (stm, succ, order, T0, num)
        self._bof = {}
        for ptr in order:   # tuple memory is reused between re-splits: the chosen re-split's own blocks first
            for i, st in enumerate(stm[ptr]): self._bof.setdefault(st['t'], (ptr, i))
        self._stm_sources = provenance
        memo[p] = (self._stm, self._stm_own, self._bof, self._succ_live, self._stm_sources)
        return self._stm

    # -- webs
    def tuples(self, w, p):
        if w in self._made:
            m = self._made[w]
            if m.get('RL') and os.environ.get('STEP2_RLTUPLE', '1') == '1':
                # the edge reload the piece gets at the end of a one-successor predecessor (run_start 'edge' start,
                # STEP2_RELOADS) is a reference of the piece at the next re-split: the 0x163 tuple of its name at that
                # block's end in the current records (diplomacy_check const 512#8: the pass-11 cut's reload in b169;
                # the pass-12 cut makes [169, 172, 217] of it, without the reload the [172, 217] run was lost; ef r87)
                stm, succ, order, T0, num = self.stm_at(p)
                key = (p, id(stm))
                if m.get('_rlk') != key:
                    nm = name_of(w); add = set()
                    for ptr in order:
                        if num.get(ptr) not in m['RL']: continue
                        for st in stm.get(ptr, ()):
                            if st['op'] == 0x163 and any(o['kind'] == 1 and o['ck'] == 2 and name_of(o.get('label') or '') == nm for o in st['dst']):
                                add.add(st['t'])
                    m['_rlk'] = key; m['_rlt'] = m['tuples'] | add
                return m['_rlt']
            return m['tuples']
        x = self.L.web(w, p - 1)
        return {t for b, t, kd in x[1]['refs']} if x else set()

    def trefs(self, lb, p):
        if lb in self._ptrefs: return self._ptrefs[lb]
        return super().trefs(lb, p)

    def _owner(self, p):
        """(name, tuple) -> predicted register of the decided piece referencing it there"""
        own = {}
        for d in self.decided:
            r = self.reg.get(d)
            if not r: continue
            for t in self.tuples(d, p):
                own[(name_of(d), t)] = r
        return own

    def _regof(self, own, o):
        """an operand's predicted register: the decided piece referencing its tuple; a reload tuple (0x163) an earlier
        re-split put in is no weight-pass reference, so its own label's register (draw_map b78: the reload of _dy#1c
        takes ebx from const 0#21's free set, the trace's pm2 at b78's end; g1d r1)"""
        if o['ck'] != 2 or not o.get('label'): return REGN.get(o['reg'])
        r = own.get((name_of(o['label']), o.get('_t')))
        if r is None and os.environ.get('STEP2_REGOF_LABEL', '1') == '1' and o['label'] in self.decided:
            r = self.reg.get(o['label'])
        return r

    def _rewrite(self, stm, w, wid, p):
        """a copy of stm whose operands of web w carry wid (and _t, the tuple)"""
        nm = name_of(w); ts = self.tuples(w, p)
        # the web's references, plus the reload tuples (0x163) an earlier re-split put in for it (no weight-pass ref)
        m = lambda o, st: self._match(o, nm) and (st['t'] in ts or o.get('label') == w) and (w, st['t']) not in self._mem
        # only the statements with an operand of this name can change: an index per statement-list object (the
        # scan of every statement for every cut web was 8 s of enemy_move's pass-56..62 step)
        ix = self._slot('_slot_rwix', stm)
        if ix is None:
            d = collections.defaultdict(list)
            for b, sts in stm.items():
                for i, st in enumerate(sts):
                    for nm_ in {name_of(o['label']) for o in st['src'] + st['dst'] if o['kind'] == 1 and o['ck'] == 2 and o.get('label')}:
                        d[nm_].append((b, i))
            ix = self._slot('_slot_rwix', stm, (stm, d))
        # STEP2_COW (px r13): the copy shares every block's list with stm except the rewritten ones (`_rwchg`);
        # cut2 copies a block's list before inserting a marker into it
        cow = os.environ.get('STEP2_COW', '1') == '1'
        out = dict(stm) if cow else {b: list(sts) for b, sts in stm.items()}
        chg = set()
        for b, i in ix[1].get(nm, ()):
            st = out[b][i]
            if any(m(o, st) for o in st['src'] + st['dst']):
                if cow and b not in chg: out[b] = list(out[b])
                chg.add(b)
                out[b][i] = dict(st, src=[dict(o, cid=wid) if m(o, st) else o for o in st['src']],
                                 dst=[dict(o, cid=wid) if m(o, st) else o for o in st['dst']])
        self._rwchg = chg
        return out

    @staticmethod
    def _match(o, nm):
        return o['kind'] == 1 and o['ck'] == 2 and o.get('label') and name_of(o['label']) == nm

    def _unseen(self, a, w):
        """STEP2_UNSEEN (sk r23): a pair of trace-served pieces that no trace commit could list. A commit lists the
        neighbours still undecided AND already made; when a is served first and w is a re-split piece born after a's
        pass (and w's commit no longer lists the decided a), the trace has no edge either way, so the missing tconf
        edge is no evidence of non-interference: Live decides. base_ecology: tmp5dc#ae (pass 1, the BaseCurrent->y
        temporary, b80) and tmp19a#120 (event_y's b80 piece, born at the pass-1 re-split); with the y temporary moved
        below tmp19a both took edx."""
        if not self._unseen_on: return False
        F = self.F; ia = F.lab2i.get(a); iw = F.lab2i.get(w)
        if ia is None or iw is None or ia == iw: return False
        S = self.S
        if os.environ.get('STEP2_UNSEENNONE', '1') == '1' and S[min(ia, iw)]['reg'] is None:
            # STEP2_UNSEENNONE (bf2): the earlier piece got no register: it stays undecided (a flagged first visit) and
            # every later commit that interferes with it lists it, so a missing edge is evidence (order_veh serve 829,
            # pass 69: ?IsMultiplayerNet@@3HA#1e6 and ?ConsoleControlTurnActive@@3HA#161, no register at pass 63,
            # are listed first by the serve-855 / 857 commits; _dest_y#e1's ebx commit does not list them, Live had
            # them interfere, starved them and cut a piece the trace never has; tmp1d04#35, no register at pass 16, is
            # listed and starved by the pass-32 commit of _text#bd)
            return False
        if iw > ia and F.born[iw] <= S[ia]['npass']: return False
        if ia > iw and F.born[ia] <= S[iw]['npass']: return False
        return True

    def _rem(self, lb, p):
        x = self._rem0(lb, p)
        if lb in self.dblock: x -= self.dblock[lb]   # (on every call: the set may be cached before the stepping)
        if lb in self.xcls: x &= self.xcls[lb]       # the byte path's class cut (STEP2_BYTEPATH)
        if os.environ.get('STEP2_CLASSCAP', '1') == '1':
            # STEP2_CLASSCAP (ef2 r90): Predict._rem gives a trace piece back a register an earlier trace serve held
            # when the model has not decided that serve the same way; never one outside the piece's class (goody_box
            # local82c#e1, a byte web {eax, ebx}: edi came back from local836#e7's own pending serve, so its 'one' note
            # lost its 6400 and local836#e7 took ebx, the trace edi at serve 99)
            c = self._class(lb)
            j = self.F.lab2i.get(lb)
            if os.environ.get('STEP2_CLASSAV', '1') == '1' and j is not None and self.S[j]['label'] == lb:
                # STEP2_CLASSAV (ef3 r93): the web's byte class (wflags) is not the piece's: a register in the trace's
                # own available set for this serve is in its class (control_turn symd35#39, wflags 0x8c: a pass-10
                # piece served esi from {ecx, edx, esi})
                c = c | set(self.S[j]['avail'])
            if not x <= c: x &= c
        return x

    def _bytepath(self, lb, p):
        """the byte path of lb's range walk (STEP2_BYTEPATH): the trace's byte events of its own serve of lb. At a tuple
        where the piece is live into the block, a byte value is present and the byte count [esp+58] is 3, VC6 cuts the
        piece's class to [0x107ac190] = {esi, edi} when it meets it (no marker; goody_box _base_id#8a serve 61: avail
        {edi}, esi held); otherwise 0x1074cf61 cuts every live undecided web's class the same way (fewer than 2 operand
        candidates) or puts it in a byte marker after the tuple, and sets the tuple's flag +0x12 |= 2. -> the byte
        markers [(tuple, webs)]"""
        j = self.F.lab2i.get(lb)
        if not self.bypath or j is None or self.S[j]['label'] != lb: return []
        X = {'esi', 'edi'}
        mk = collections.OrderedDict()
        def cur(w, t):
            if w in self.alive: return w
            nm = name_of(w)
            return next((x for x in sorted(self.alive) if name_of(x) == nm and t in self.tuples(x, p)), None)
        for x in self.byev.get(j, ()):
            if x['kind'] == 'bR':
                self.xcls[lb] = X
            elif x['kind'] == 'bW':
                w = cur(x['web'], x['t'])
                bwc = self.__dict__.setdefault('_bwcut', {})
                if w is not None and w not in self.decided and self.xcls.get(w) == X and w != lb and \
                        bwc.get(w, j) != j and w.startswith('const ') and os.environ.get('STEP2_BWMARK', '1') == '1':
                    # STEP2_BWMARK (bf2): a web an earlier serve's byte path already cut to {esi, edi} cannot be cut
                    # again: 0x1074cf61 puts it in a byte marker after the tuple instead, once (order_veh serve 607,
                    # pass 56: const 1#214, cut at serve 606 (bW), meets sym3b#20a's byte path at two tuples of b660;
                    # the trace makes one marker carrying it and ends the pass; the model went on, one pass behind).
                    # Constants only: enemy_strategy serve 68, pass 6: _proto_id#6b, tmp1db3#1fe, tmp1db6#200 and
                    # tmp1dc0#201, cut at serve 42, are met again (bW) and the trace makes no marker
                    if not any(w in ws for ws in mk.values()): mk.setdefault(x['t'], []).append(w)
                elif w is not None and w not in self.decided:
                    self.xcls[w] = X; bwc.setdefault(w, j)
            elif x['kind'] == 'bC':
                self.b2.add(x['t']); mk.setdefault(x['t'], [])
            elif x['kind'] == 'bM':
                w = cur(x['web'], x['t'])
                if w is not None and w != lb: mk.setdefault(x['t'], [])
                if w is not None and w != lb and w not in mk[x['t']]: mk[x['t']].append(w)
        if os.environ.get('STEP2_BYTEMK', '1') != '1': return []
        return [(t, ws) for t, ws in mk.items() if ws]

    def _rem0(self, lb, p):
        """Predict._rem, except for a trace web the trace never served: its logged initial set (fixed and hard
        registers already out), less the registers of the decided pieces that took them from it (the trace's commit
        lists for its pieces, Live for predicted ones)"""
        j = self.F.lab2i.get(lb)
        if lb in self.rem: return self.rem[lb]
        # a trace web whose register serve belongs to a later life of its id (inserted into the worklist again after
        # this pass, before that serve) is a web the trace never served in this life: its own logged set, not that
        # later serve's (enemy_strategy sym2a#192: inserted at passes 5 and 58, served at 58 with five registers; at
        # pass 5 the commits left it {esi} and _region#5b's esi starved it, a pass end; ef r87, rejected then (enemy_strategy
        # 401 -> 377); on since ef2 r90: with the byte path and CLASSCAP no suite function drops, 2445 -> 2458 (give_hints
        # _this#112, served at 112 in its second life, is starved by _y#2a's edi at the pass-6 end; 210 -> 220).
        # STEP2_LATERLIFE=0 restores)
        later = j is not None and self.S[j]['reg'] and lb in self.cls and os.environ.get('STEP2_LATERLIFE', '1') == '1' \
            and any(p < q <= self.S[j]['npass'] for q in (self.s2.get('ins') or {}).get(lb, ()))
        if (j is None or not self.S[j]['reg'] or later) and lb in self.cls:
            # a reused id (cut at pass q, alive again after it): its own logged set and commits are the ones after q,
            # the earlier ones are the old web's (draw_map const 0#21: the pass-5 commit of _old_y#f took ebx from the
            # old web; the pass-7 web still has ebx and _dy#1c starves it; g1d r1)
            q = getattr(self, '_cutq', {}).get(lb) if os.environ.get('STEP2_REUSE_REM', '1') == '1' else None
            x = set(self.cls[lb]); iref = -1
            if q is not None:
                for i, sv in enumerate(self.serves):
                    if i < len(self.S) and self.S[i]['npass'] > q and lb in sv['webs']:
                        x = set(sv['left'][lb]) | ({sv['reg']} if sv['reg'] else set()); iref = i; break
                if iref < 0 and os.environ.get('STEP2_REUSE_FRESH', '1') == '1':
                    # no log of the new web yet: its class less the base and the decided neighbours (Predict's rule)
                    self.rem.pop(lb, None)
                    return Predict._rem(self, lb, p)
            for d in self.decided:
                r = self.reg.get(d)
                if not r or r not in x: continue
                jd = self.F.lab2i.get(d)
                if jd is not None and not is_cut(d):
                    if lb in self.serves[jd]['webs'] and (q is None or jd > iref): x.discard(r)
                elif self.L.interferes(lb, d, p - 1): x.discard(r)
            self.rem[lb] = x
            return x
        if os.environ.get('STEP2_LEFTSEED', '1') == '1' and j is not None and self.S[j]['reg'] and self.S[j]['label'] == lb:
            # STEP2_LEFTSEED (bf2): a trace-served piece queried before its own serve (as a neighbour) has the set the
            # trace's commits give it up to the current serve, not its available set at its own later serve
            # (base_build serve 156, pass 17: _base_id#cd, served at 161 with avail {edi}; the model seeded {edi}
            # plus the re-added ecx and missed eax, so tmp536#15f's eax preference note was dropped and it took eax;
            # the serve-156 commit lists _base_id#cd with {eax, edi, edx, esi} left, the trace's pick is ecx).
            # The latest commit up to the current serve that lists the piece gives its set, less the registers of
            # the model's later decided neighbours; with none, Predict's set (the class less Live's decided
            # neighbours is wrong: enemy_strategy serve 18, _movement#97 lost eax / edx to them)
            jc = self.F.lab2i.get(getattr(self, '_cur_lb', None))
            if jc is not None and jc < j and self.S[jc]['label'] == getattr(self, '_cur_lb', None):
                k0 = next((k for k in range(min(jc, len(self.serves) - 1), -1, -1) if lb in self.serves[k]['webs']), None)
                if k0 is not None:
                    # the current serve's own commit counts too (its set before the serve: left plus its register,
                    # when that register is in its class: base_build serve 363, tmp316d#2ce of class {ebx, ecx} has
                    # {ecx} left after tmp2de5#2b8 takes edx)
                    x = set(self.serves[k0]['left'][lb]) | ({self.serves[k0]['reg']} & set(self.cls.get(lb) or self._class(lb)) if k0 == jc and self.serves[k0]['reg'] else set())
                    for d in self.decided:
                        r = self.reg.get(d)
                        if not r or r not in x: continue
                        jd = self.F.lab2i.get(d)
                        if jd is not None and not is_cut(d):
                            if jd > k0 and jd < len(self.serves) and lb in self.serves[jd]['webs']: x.discard(r)
                        elif self.L.interferes(lb, d, p - 1): x.discard(r)
                    return x   # not cached: its own serve still reads Predict's set
        return Predict._rem(self, lb, p)

    # -- the range walk
    def walk_hits(self, lb, p, j=None):
        """the unflagged demand = regs tuples the range walk of lb visits (in visit order), flagging them"""
        if j is not None and self.S[j]['label'] == lb:
            # a piece the trace served: its own walk's demand (the decided set it saw is the prediction's up to the
            # changes; demand counts the registers of the decided pieces live at the tuple)
            tps = [(g['t'], g['block']) for g in self.visit.get(j, ()) if g['demand'] == g['regs']]
        else:
            # a predicted piece: demand = regs where some trace serve no later than this many decisions found it
            n = len([d for d in self.decided if self.reg.get(d)])
            seen = self._range_tuples(lb, p)
            tps = [(t, None) for t in seen if t in self.D and self.D[t] <= n]
        hits = [x for x in tps if x[0] not in self.flagged]
        self.flagged |= {t for t, b in hits}
        return hits

    def locate(self, t, block=None):
        """(record, index) of tuple t at the current statement lists; tuple memory is reused between re-splits, so
        a block number (from the gate record) picks the right one"""
        stm, succ, order, T0, num = self._stm
        if block is not None:
            for ptr in order:
                if num[ptr] != block: continue
                for i, st in enumerate(stm[ptr]):
                    if st['t'] == t: return ptr, i
            return None, None   # a tuple the records of that block do not have (inserted since): unknown
        return self._bof.get(t, (None, None))

    def _range_tuples(self, w, p):
        """the tuples of w's range: blocks it is live through whole, and from its first reference (or the block start
        when live in) to its last (or the block end when live out) in the others"""
        stm, succ, order, T0, num = self.stm_at(p)
        x = self.L.web(w, p - 1)
        if not x: return []
        d = x[1]; ts = self.tuples(w, p)
        live = {b for b in d['live'] if b is not None}
        out = []
        for ptr in order:
            b = num[ptr]
            if b not in live and not any(st['t'] in ts for st in stm[ptr]): continue
            sts = [st for st in stm[ptr] if st['b9'] & 1]
            idx = [i for i, st in enumerate(sts) if st['t'] in ts]
            if b in d.get('thru', ()) or not idx:
                out += [st['t'] for st in sts]; continue
            lo = 0 if b in d.get('livein', ()) else min(idx)
            hi = len(sts) - 1 if any(y > b for y in live) else max(idx)
            out += [st['t'] for st in sts[lo:hi + 1]]
        return out

    def web_live(self, w, p):
        """statement-level liveness of web w over the statement records: per block its events [(index, kind)]
        ('u' use, 'd' full definition, 'p' partial), and the blocks it is live into / out of"""
        key = (w, p)
        if getattr(self, '_wl_p', None) != p: self._wl = {}; self._wl_p = p
        if key in self._wl: return self._wl[key]
        stm, succ, order, T0, num = self.stm_at(p)
        nm = name_of(w); ts = self.tuples(w, p)
        _c = self._slot('_slot_ix', self._stm)
        if _c is not None: self._ix = _c
        else:
            # operand index of the current statement lists: name -> [(record, index, kind, label, tuple)]
            self._ix_of = self._stm; self._ix = collections.defaultdict(list)
            for ptr in order:
                for i, st in enumerate(stm[ptr]):
                    if not st['b9'] & 1: continue
                    for o in st['src']:
                        if o['kind'] == 1 and o['ck'] == 2 and o.get('label'):
                            self._ix[name_of(o['label'])].append((ptr, i, 'u', o['label'], st['t']))
                    for o in st['dst']:
                        if o['kind'] == 1 and o['ck'] == 2 and o.get('label'):
                            self._ix[name_of(o['label'])].append((ptr, i, 'p' if o['fl'] & 0xf else 'd', o['label'], st['t']))
            self._slot('_slot_ix', self._stm, self._ix)
        ev = {}
        xs = self._ix.get(nm, ())
        x0 = self.L.web(w, p - 1)
        span0 = ({b for b in x0[1]['live']} | {b for b, t, kd in x0[1]['refs']}) if x0 else set()
        # an operand label is the tracer's name for the node pointer: a reused pointer can carry a label it held
        # before (draw_map current source, pass 14: `const 0#1c` on b88 operands outside const 0#1c's blocks, the walk
        # of const 0#31 carried it and ended the pass; g1d r1). A label match counts inside the web's blocks only.
        lspan = (lambda ptr: num[ptr] in span0 or num[ptr] == 65535) if os.environ.get('STEP2_LABELSPAN', '1') == '1' else (lambda ptr: True)
        # a rematerialization clone the commit of this very re-split puts in (0x1074c92b) is no definition of the web
        # at the walk, which runs before the commit: matched by its label only, it is left out (diplomacy_check pass 11:
        # tmpb55#d1 = k6 + tmp9a2 cloned into b292 ended its live range there; the walk of tmp11c6#11b carries it; g1g r1)
        cl_ = self._clones(p) if os.environ.get('STEP2_CLONELIVE', '1') == '1' else {}
        for n_, (ptr, i, k, lab, t) in enumerate(xs):
            mine = t in ts or (lab == w and lspan(ptr) and t not in cl_)
            if not mine and k == 'd' and os.environ.get('STEP2_RELOADDEF', '1') == '1' and stm[ptr][i]['op'] == 0x163:
                # a reload an earlier re-split put in front of a run carries the parent's label: it is the definition
                # of the piece whose reference comes next in the block (draw_map const 0#1d at pass 8: the reload of
                # `const 0#21` before its b72 use; the walk's live set has no const 0#1d above it; g1d r1)
                nx = next((y for y in xs[n_ + 1:] if y[0] == ptr), None)
                mine = nx is not None and nx[2] == 'u' and (nx[4] in ts or (nx[3] == w and lspan(ptr)))
            if mine:
                e = ev.setdefault(ptr, [])
                if (i, k) not in e: e.append((i, k))
        if os.environ.get('STEP2_TUPREF', '1') == '1' and x0:
            # STEP2_TUPREF (bf2): a reference the weight pass lists for the web at a tuple whose operand for it has no
            # web label (kind 1, ck != 2) is not in the operand index; it is still a use or definition there.
            # order_veh serve 180, pass 8: tmp1d4a#211 (class {ebx}) is used at b455 tuple 13604192 (op 51) through
            # an unlabeled ck-3 operand; without the use the model had it dead in b454, the walk marker after
            # 14856896 left it out (the trace carries it: 21 webs), it kept its old id, and the pass-9 commit's byte
            # partition had 2 webs (per-web fallback) instead of the trace's 3 (_faction#aa~1 cut differently, the
            # replay left the trace at serve 185)
            for b_, t_, kd in x0[1]['refs']:
                if b_ == 65535 or b_ is None or kd not in ('u', 'd', 'p'): continue
                ptr, i = self.locate(t_, b_)
                if ptr is None or not lspan(ptr): continue
                if any(j_ == i for j_, k_ in ev.get(ptr, ())): continue
                st = stm[ptr][i]
                if not any(o['kind'] == 1 and o['ck'] != 2 and not o.get('label') for o in (st['src'] if kd == 'u' else st['dst'])): continue
                ev.setdefault(ptr, []).append((i, kd))
        if os.environ.get('STEP2_LATERRL', '1') == '1' and '#' in w and not is_cut(w):
            # STEP2_LATERRL (ef5 r100): a reload (0x163) the trace's weighting lists for the web in a block (index -1:
            # inserted since the records) that the current records lack is its definition there. The records of a
            # re-split are made before its commit puts the reloads in, so a pass that reuses an earlier pass's records
            # lacks them (ReportIF::on_status pass 22: const 1#166's reload at the end of b41 is in the pass-30 records
            # only; the model had it live in through b41, and the walk of local8d4#dd carried it at tuple 20 and ended
            # the pass; the trace makes no marker). Its place: after the nearest earlier tuple of another re-split's
            # record that has it, else before the block's first use, else at the block end
            tb = Predict.trefs(self, w, p)   # the trace's weighting (a twin's own table has the model's blocks)
            rlb = {b for b, xs in tb.items() if b != 65535 and any(x[2] == 355 for x in xs)}
            byn = self._slot('_slot_byn', self._stm)
            if byn is None:
                byn = collections.defaultdict(list)
                for ptr in order: byn[num[ptr]].append(ptr)
                self._slot('_slot_byn', self._stm, byn)
            for ptr in sorted((ptr for b in rlb for ptr in byn.get(b, ())), key=self._slot_pos(order).__getitem__):
                b = num[ptr]
                if any(k == 'd' for i, k in ev.get(ptr, ())): continue
                pos = self._later_reload(w, b, stm[ptr])
                if pos is None:
                    us = [i for i, k in ev.get(ptr, ()) if k == 'u']
                    pos = (min(us) - 0.5) if us else len(stm[ptr])
                ev.setdefault(ptr, []).append((pos, 'd'))
        if os.environ.get('STEP2_EDGERL', '1') == '1':
            # STEP2_EDGERL (px r15): a cut that ended before pass p put a reload of the web into an edge block whose
            # current record predates the cut (the trace's edge record names the label and the tuple): the reload is
            # the web's definition there, so it is not live into the edge block (base_build pass 34: the pass-33 cut
            # reloads const 0#2fe in edge block 20760456, b1963 -> b1971, whose record is from pass 25; the model
            # had it live out of b1963 and tmp304f#274's walk carried it; the trace makes no marker)
            eix = self.__dict__.setdefault('_erlix', None)
            if eix is None:
                eix = self._erlix = collections.defaultdict(list)
                for e in self.s2['edge']:
                    if e.get('label'): eix[e['label']].append(e)
            for e in eix.get(w, ()):
                if e['npass'] >= p or e['block'] not in stm: continue
                ptr = e['block']
                if any(k == 'd' for i, k in ev.get(ptr, ())): continue
                if any(st['t'] == e['t'] for st in stm[ptr]): continue
                ev.setdefault(ptr, []).append((-0.5, 'd'))
        for ptr in ev: ev[ptr].sort(key=lambda x: (x[0], x[1] != 'u'))
        gen ={b for b, e in ev.items() if e[0][1] in 'up' or any(k == 'u' for i, k in e if i == e[0][0])}
        kill = {b for b, e in ev.items() if any(k == 'd' for i, k in e)}
        # a piece is live only inside its own blocks (it starts at a reload where it enters them)
        x = self.L.web(w, p - 1)
        span = {b for b in (x[1]['live'] if x else ())} | {b for b, t, kd in (x[1]['refs'] if x else ())}
        inspan = lambda ptr: num[ptr] in span or num[ptr] == 65535
        # the backward fixpoint over the listed blocks, as a worklist on their predecessors (the round-robin sweep
        # repeated the whole order per added block: 45 s of enemy_move's 55 s pass-150 step)
        if self._slot('_slot_preds', self._stm) is None:
            pr = collections.defaultdict(list)
            sl_ = getattr(self, '_succ_live', None) or succ
            for b in order:
                for x in sl_.get(b, ()): pr[x].append(b)
            self._slot('_slot_preds', self._stm, pr)
        pr = self._slot('_slot_preds', self._stm)
        lin = {b for b in gen if inspan(b)}; q = list(lin)
        while q:
            x = q.pop()
            for b in pr.get(x, ()):
                if b not in lin and b not in kill and inspan(b): lin.add(b); q.append(b)
        lout = {b for x in lin for b in pr.get(x, ())}
        self._wl[key] = (ev, lin, lout)
        return self._wl[key]

    def _later_reload(self, w, b, cur):
        """STEP2_LATERRL: the place (a fractional index into the current records `cur` of block b) of web w's reload
        found in another re-split's records of that block, or None"""
        # the first matching reload does not depend on `cur`: found once per (web, block)
        ck = getattr(self, '_lrl', None)
        if ck is None: ck = self._lrl = {}
        if (w, b) not in ck:
            wid = T_label_id(w); hit = None
            for s in self._split_snapshots():
                for b_, ptr_, T, sc in s['blocks']:
                    if b_ != b: continue
                    sts = s['stm'].get((b_, ptr_), [])
                    for j, st in enumerate(sts):
                        if st['op'] != 355 or not any(o.get('label') == w or (o.get('cid') == wid and o.get('label') and
                                                      name_of(o['label']) == name_of(w)) for o in st['dst']): continue
                        hit = (sts, j); break
                    if hit: break
                if hit: break
            ck[(w, b)] = hit
        hit = ck[(w, b)]
        if hit is None: return None
        sts, j = hit
        pos_of = {st['t']: i for i, st in enumerate(cur)}
        for k in range(j - 1, -1, -1):
            if sts[k]['t'] in pos_of: return pos_of[sts[k]['t']] + 0.5
        return -0.5

    def _live_maybe(self, w, p, ptr):
        """STEP2_LIVEPRE (px r13): False when web_live(w, p) cannot put an event in ptr or have ptr live out: no
        operand of w's name in ptr, no LATERRL reload block there, and no successor inside w's span (lin is inside it)"""
        if getattr(self, '_wl_p', None) == p and (w, p) in self._wl: return True
        stm, succ, order, T0, num = self.stm_at(p)
        c = self._slot('_slot_lpre', self._stm)
        if c is None:
            nix = collections.defaultdict(set)
            for ptr_ in order:
                for st in stm[ptr_]:
                    if not st['b9'] & 1: continue
                    for o in st['src'] + st['dst']:
                        if o['kind'] == 1 and o['ck'] == 2 and o.get('label'): nix[name_of(o['label'])].add(ptr_)
            c = self._slot('_slot_lpre', self._stm, (self._stm, nix, {}))
        if ptr in c[1].get(name_of(w), ()): return True
        x = self.L.web(w, p - 1)
        span = ({b for b in x[1]['live']} | {b for b, t, kd in x[1]['refs']}) if x else set()
        if any(num.get(y) in span or num.get(y) == 65535 for y in (getattr(self, '_succ_live', None) or succ).get(ptr, ())): return True
        if os.environ.get('STEP2_LATERRL', '1') == '1' and '#' in w and not is_cut(w):
            k = (w, p)
            if k not in c[2]:
                tb = Predict.trefs(self, w, p)
                c[2][k] = {b for b, xs in tb.items() if b != 65535 and any(y[2] == 355 for y in xs)}
            if num[ptr] in c[2][k]: return True
        return False

    def live_after(self, w, p, ptr, i):
        if os.environ.get('STEP2_LIVEPRE', '1') == '1' and not self._live_maybe(w, p, ptr): return False
        ev, lin, lout = self.web_live(w, p)
        e = [(j, k) for j, k in ev.get(ptr, ()) if j > i]
        if e and e[0][1] in 'up' and os.environ.get('STEP2_MKSTART', '1') == '1':
            # STEP2_MKSTART (ef3 r93): a split marker (op 434) of an earlier re-split between t and the next use that
            # carries the web's id or the id of another web of its name starts the piece there (the use is the
            # marker's reload): not live after t (TutWin::tut_win pass 4, b51: markers after tuples 9 and 10 carry
            # const 5#12; the model's const 5#47 [use at 12] was carried by _y#13's walk marker after 9, the trace's not)
            stm = self._stm[0]
            ids = self._name_ids(name_of(w))
            for j in range(i + 1, e[0][0]):
                st = stm[ptr][j]
                if st['op'] == 434 and st['mk'] and any(has(st, x) for x in ids): return False
        if e: return e[0][1] in 'up'
        if ptr not in lout: return False
        before = [(j, k) for j, k in ev.get(ptr, ()) if j <= i]
        return bool(before) or ptr in lin

    def _name_ids(self, nm):
        """the web ids of every trace label with this name (STEP2_MKSTART)"""
        if not hasattr(self, '_nids'):
            self._nids = collections.defaultdict(set)
            for x in set(self.tlabels) | set(self.F.lab2i):
                if '#' in x and not is_cut(x):
                    try: self._nids[name_of(x)].add(T_label_id(x))
                    except ValueError: pass
        return self._nids.get(nm, set())

    def carried(self, t, p, lb, block=None):
        """webs a split marker after tuple t carries (0x10724e7c): the walk's live set copied, minus the tuple's own
        operand webs (src and dst), minus the set passed in, which is the decided pieces (the walked one included;
        traced at 0x10716346, BACKEND 108.1): the alive undecided webs live after t that are not its operands"""
        stm, succ, order, T0, num = self.stm_at(p)
        ptr, i = self.locate(t, block)
        if ptr is None: return []
        st0 = stm[ptr][i]
        ops = {(name_of(o['label']), o['label']) for o in st0['src'] + st0['dst'] if o['kind'] == 1 and o['ck'] == 2 and o.get('label')}
        opn = {x[0] for x in ops}
        out = []
        for w in sorted(self.alive):
            if w == lb or (w in self.decided and self.reg.get(w)): continue
            # STEP2_CARRYFLAG (ef4 r98): a web its first visit put back flagged with no register (0x1071700b) is not
            # carried by a later serve's walk marker (ReportIF::on_status serve 151: tmp13d8#101, _other#163,
            # tmp13d0#119, first-visited at 148-150; the trace's local8d4#dd makes no marker)
            if os.environ.get('STEP2_CARRYFLAG', '0') == '1' and w in getattr(self, 'flag40', ()): continue
            if name_of(w) in opn and (t in self.tuples(w, p) or any(l == w for _, l in ops)): continue
            if os.environ.get('STEP2_MKOPND', '1') == '1' and st0['op'] == 434 and st0['mk'] and \
                    any(has(st0, x) for x in self._name_ids(name_of(w))):
                # STEP2_MKOPND (bf2): a split marker an earlier re-split put in is, by the time a later walk reaches
                # it, the reload (op 1) defining the piece of the web it carries: that piece is the tuple's own
                # operand, not carried (order_veh serve 159, pass 8: the serve-158 marker after 17097268 in b688
                # carries symadd#8; the trace's gate there is op 1, demand 6, and makes no marker; the model's walk
                # carried symadd#46 and ended pass 8, every later pass one off the trace's)
                continue
            if self.live_after(w, p, ptr, i): out.append(w)
        if os.environ.get('STEP2_EXTRA', '1') == '1':
            for w in self.extra(st0, t, p, lb):
                if w not in out: out.append(w)
        return out

    def extra(self, st0, t, p, lb):
        """the webs the split path adds to the marker set (ebx, 0x107163b9-0x1071648e, BACKEND 114): every constant
        source of the tuple with no register (not the walked piece); then, when the count of register-less source uses
        (flag +0x11 & 0x10 clear, constants out) exceeds [esp+28] - [esp+14] at the tuple, the lowest-priority such
        source web"""
        def cur(o):
            lb_ = o.get('label')
            if not lb_ or o['kind'] != 1 or o['ck'] != 2: return None
            if lb_ in self.alive and t in self.tuples(lb_, p): return lb_
            nm = name_of(lb_)
            return next((w for w in sorted(self.alive) if name_of(w) == nm and t in self.tuples(w, p)), None)
        def imm(o):
            # STEP2_IMMCONST (bf2 r4): a register-less constant web's use is recorded as an immediate source (kind 7,
            # cand = the value), not as its candidate; the split path still counts it as a constant source and the
            # marker carries it (battle_fight serve 790, pass 47: tmp1a44#5's walk at b322 tuples op 46/47 `x op 1088`
            # carries const 1088#391, whose tuples are exactly those two; the model made no marker and ran pass 47 on)
            if o['kind'] != 7 or os.environ.get('STEP2_IMMCONST', '1') != '1': return None
            for w in sorted(self.alive):
                nm = name_of(w)
                if not nm.startswith('const '): continue
                try: v = int(nm.split(' ', 1)[1], 0)
                except ValueError: continue
                if (v - o['cand']) % (1 << 32) == 0 and t in self.tuples(w, p): return w
            return None
        out = []; n60 = 0; cand = []
        for o in st0['src']:
            w = imm(o)
            if w is not None:
                if w != lb and not self.reg.get(w) and w not in out: out.append(w)
                continue
            w = cur(o)
            if w is None or w == lb or self.reg.get(w): continue
            const = o['width'] == 0xd
            if not o['fl'] & 0x1000:
                if not const: n60 += 1
                cand.append(w)
            if const: out.append(w)
        if t in self.G60 and os.environ.get('STEP2_C60CAP', '0') == '1':
            # STEP2_C60CAP (ef3 r93): the traced [esp+60] counts the register-less candidate sources, constants
            # included, at the gate; the split path's constant loop (0x107163f9) counts it down, so it adds at most
            # that many constants (TutWin::tut_win serve 20: c60 0 at both demand = regs tuples of b51, the model
            # carried const 5#47@4.1 and ended pass 4 there; the trace makes no marker)
            out = out[:max(0, self.G60[t])]
        g = self.G.get(t)
        c60m = os.environ.get('STEP2_C60', '2')
        if t in self.G60 and c60m == '2':
            # STEP2_C60=2 (ef5 r100, default): the traced [esp+60] as a cap only. Where the trace counts fewer
            # register-less sources than the snapshot, the snapshot's last-use flags are stale (give_hints serve 146:
            # tmpa93#1f, c60 0, the model's count 1 made a walk marker and ended pass 13; serve 157 tmpaa4#153 the
            # same); where it counts more, the count is not the tuple's own sources (TutWin::tut_win serve 1: c60 2
            # at a `_flags & k` tuple with one candidate source) and the model's count stands. =1 (ef2) takes the
            # traced count both ways (tut_win 37 -> 33, goody_box 256 -> 252)
            n60 = min(n60, self.G60[t] - sum(1 for o in st0['src'] if cur(o) is not None and cur(o) != lb and not self.reg.get(cur(o))
                                             and o['width'] == 0xd and not o['fl'] & 0x1000))
        if t in self.G60 and c60m == '1':
            # STEP2_C60 (ef2 r90): the traced [esp+60] less the constant sources the split path's loop counts down
            # (0x107163f9). The statement snapshot's flag +0x11 & 0x10 is the last-use flag of the snapshot's pieces:
            # after a cut it changes (tour serve 41, 0x...616: tmp76b's use is the last of #11d [83], c60 0, the
            # snapshot's #ca [83, 85] flag clear; the model's extra web made tour's pass-3 walk marker)
            n60 = self.G60[t] - sum(1 for o in st0['src'] if cur(o) is not None and cur(o) != lb and not self.reg.get(cur(o))
                                    and o['width'] == 0xd and not o['fl'] & 0x1000)
        if g is not None and cand and n60 > g[1] - g[0]:
            w = min(cand, key=lambda x: (self.prio(x, p) if self.prio(x, p) is not None else 10 ** 6))
            if w not in out: out.append(w)
        return out

    # -- the walk's marker post-pass
    def _c56(self, st, P, p):
        """0x10725c56: the source operand web of split tuple st that the post-pass turns into a memory operand (a web
        label) or None. The tuple: opcode 1..0x143, [t+8] != 0xe, a destination (if any) that is a candidate with at least
        two sources, no memory/kind 5/6 source; the operand: the first source candidate web (class 2) with no register,
        not the walked piece, not a constant or temporary symbol, not the destination's candidate; opcodes 0xca/0xcb
        none; 0x33 only its first source."""
        if not (0 < st['op'] < 0x144) or st['b8'] == 0xe: return None
        t = st['t']
        if t in self.xf:   # the trace transformed this tuple: its records show the operand as memory already
            for nm in self.xf[t]:
                for w in sorted(self.alive):
                    if name_of(w) == nm and w != P and not self.reg.get(w) and t in self.tuples(w, p) and (w, t) not in self._mem:
                        return w
            return None
        if st['dst'] and (st['dst'][0]['kind'] != 1 or len(st['src']) < 2): return None
        if any(o['kind'] in (2, 5, 6) for o in st['src']): return None
        if st['op'] in (0xca, 0xcb): return None
        for j, o in enumerate(st['src']):
            if o['kind'] != 1 or o['ck'] != 2 or not o.get('label'): continue
            if st['op'] == 0x33 and j: return None
            if o['width'] in (0xd, 3): continue
            if st['dst'] and st['dst'][0].get('cand') == o.get('cand'): continue
            nm = name_of(o['label'])
            ws = [w for w in self.alive if name_of(w) == nm and t in self.tuples(w, p) and (w, t) not in self._mem]
            if not ws: continue
            w = ws[0]
            if w == P or self.reg.get(w): continue
            return w
        return None

    def postpass(self, P, p, walk):
        """0x10724f3c on the walk's markers: the batch R = the union of the marker sets; Z = its non-constant webs
        with benefit > 0. Per marker (list order: the newest first) that carries a Z web and whose tuple has a
        transformable source operand W (_c56): alone, the marker carries W instead of its Z webs and they leave the
        batch; with other markers (the second test compares the marker with itself, so it is the Z part again), a W with
        benefit > 0 leaves the marker as it is, otherwise the marker drops its Z webs (they stay in the batch) and
        carries W. W's reference at the tuple becomes memory and the tuple can split again (flag +0x12 cleared).
        -> (walk, batch)"""
        R = list(dict.fromkeys(w for t, ws, loc in walk for w in ws))
        if not self.postpass_on or not walk: return walk, R
        Z = {w for w in R if not w.startswith('const') and (self.benefit(w, p) or 0) > 0}
        stm = self._stm[0]
        out = list(walk)
        for idx in reversed(range(len(walk))):
            t, ws, (ptr, i) = walk[idx]
            e = [w for w in ws if w in Z]
            if not e or ptr is None: continue
            if t in self.b2: continue   # flag byte +0x12 != 1 (0x1072505d): a byte-path tuple is not transformed
            W = self._c56(stm[ptr][i], P, p)
            if W is None: continue
            # STEP2_PPBEN=1: the benefit test for a lone marker too (order_veh pass 1 b306: the model turns _faction#c3
            # (benefit 698) into memory and drops 29 webs from the marker, the trace cuts them, _territory#ad among them;
            # order_veh 477 -> 497 but diplomacy_check 209 -> 162 (its pass-1 traced transform, W benefit > 0), suite
            # 2420 -> 2388: rejected, off; ef r87)
            if os.environ.get('STEP2_PPSHARE', '1') == '1':
                # STEP2_PPSHARE (ef2 r90, read from 0x10724fc1-0x107250c5): the second loop walks the OTHER markers
                # (it skips the current list node) and collects the M&Z webs another marker also carries; only when
                # some are shared does W.benefit > 0 skip the marker. Otherwise M loses M&Z and R loses the unshared
                # ones (a shared web stays in R through the other marker)
                # STEP2_PPORIG (bf2 r6): the other markers' sets as the walk made them, not as this loop already
                # transformed them (gen_terrain_poly pass 55, sym36#1f6: markers b401 and b397 both carry _a5#11; the
                # b401 marker became memory first, and tested against that, _a5#11 left the batch the trace keeps it in:
                # its 14 webs. Suite fid7 unchanged, 5822)
                others = set()
                for j, x in enumerate(walk if os.environ.get('STEP2_PPORIG', '1') == '1' else out):
                    if j != idx: others.update(x[1])
                shared = [w for w in e if w in others]
                if shared and (self.benefit(W, p) or 0) > 0: continue
                R = [w for w in R if w not in e or w in shared]
            elif len(walk) > 1 or os.environ.get('STEP2_PPBEN', '0') == '1':
                if (self.benefit(W, p) or 0) > 0: continue
            else:
                R = [w for w in R if w not in e]
            out[idx] = (t, [w for w in ws if w not in e] + [W], (ptr, i))
            if W not in R: R.append(W)
            self._mem.add((W, t)); self.flagged.discard(t)
            self.events.append((p, 'postpass', t, W, len(e)))
        return out, R

    # -- the cut
    def _flags_before_pass(self, label, p):
        """Entry observations and completed picks; legacy captures have pick-only input."""
        entries = self.s2.get('entry_flags', {})
        if entries:
            known = [(q, 0, flags[label]) for q, flags in entries.items() if q <= p and label in flags]
            known += [(q, 1, flags) for q, flags in self.pf.get(label, ()) if q < p]
            return max(known, key=lambda x: (x[0], x[1]))[2] if known else None
        known = [flags for q, flags in self.pf.get(label, ()) if q <= p]
        return known[-1] if known else None

    def _refresh_cut_classes(self, starved, p):
        # Predict's merged wflags can contain a byte restriction from a later
        # pass. Dispatch the cut with the class known before this pass's picks;
        # newly created pieces then inherit that class through _new_piece.
        if not self.s2.get('entry_flags'):
            return
        for label in starved:
            flags = self._flags_before_pass(label, p)
            if flags is not None:
                previous, kind = self.wflags.get(label, (0, 0))
                self.wflags[label] = ((previous & ~0x80) | ((flags >> 8) & 0x80), kind)

    def cut2(self, starved, walk, p, trig_cls, batch=None):
        """pieces of the starved webs (per-web placer when it applies) and of the webs the walk markers carry.
        walk = [(tuple, [webs])]"""
        self._refresh_cut_classes(starved, p)
        stm, succ, order, T0, num = self.stm_at(p)
        cls = set(trig_cls or self.full)
        webs = list(dict.fromkeys(list(starved) + (list(batch) if batch is not None else [w for t, ws, loc in walk for w in ws])))
        self._cutting = set(webs); self._taken = set(); self._dropped = []; self._cutp = p + 1
        self._dead_definitions = []
        self._cutall = getattr(self, '_cutall', set()) | set(webs)
        region = [w for w in starved if not (self.nblocks < 100 or len([x for x in starved if self._class(x) == self._class(w)]) < 3)]
        out = []
        rmk = {}; rbare = {}; rcls = {}
        if region and getattr(self, 'region_runs', os.environ.get('STEP2_REGION_RUNS', '1') == '1'):
            # the region partition's markers (Predict.regions on the predicted held sets, BACKEND 104.16) as marker
            # statements; the region webs' pieces then come from the splitter like the others (walk markers too)
            self._k = p - 1; self._part = p - 1
            byte = [w for w in region if self._class(w) != self.full]
            for part in ([byte, [w for w in region if w not in byte]] if byte else [region]):
                if not part: continue
                # STEP2_RGCLS (ef2 r90): the partition's register class is the region webs' own, not the trigger's
                # (diplomacy_check pass 11: trigger _other_history#b1 byte {eax, ebx, ecx, edx}, five REG6 constants /
                # globals starved; the traced partition has b178 held {eax, ebx, ecx, edx, esi} free {edi} in region 1,
                # the model with the trigger's class found no free register there and cut the region at 178)
                rc = self._class(part[0]) if part is byte or os.environ.get('STEP2_RGCLS', '1') == '1' else cls
                rg = self.regions(part, rc)
                bare = {b for b, r in rg.items() if r is None}
                for w in part: rmk[w] = set(self._markers); rbare[w] = bare; rcls[w] = rc
            self.events.append((p, 'region', region))
            region = []
        for w, mk in self._force.items():
            rmk[w] = set(mk); rbare[w] = set()
        if region:
            got = super().cut(region, p, trig_cls)
            for pc in got:   # a region piece equal to a trace piece keeps its label (as the per-web pieces do)
                tw = self._tw_get((name_of(pc['parent']), frozenset(pc['R']) - {65535}, p + 1), pc, p)
                if tw and self._twin_free(tw):
                    pc['label'] = tw; self._taken.add(tw)
                self._made[pc['label']] = dict(parent=pc['parent'], R=set(pc['R']), L=set(pc['L']),
                                               tuples={t for b, t, kd in pc['refs']})
            out += got
            self.events.append((p, 'region', region))
        n = 0
        for w in webs:
            if w in region: continue
            n += 1
            wid = SYN0 + n
            ts = self.tuples(w, p)
            if not ts: continue
            sw = self._rewrite(stm, w, wid, p)
            tw = None if (w in self._made and w not in self.F.lab2i) or is_cut(w) else (T_label_id(w) if '#' in w else None)
            # the walk's split markers exist before the placer runs (they end or reset its walks): insert them first
            cow = os.environ.get('STEP2_COW', '1') == '1'
            if cow:
                sm = dict(sw); own_ = set(self._rwchg)
            else:
                sm = {b: list(sts) for b, sts in sw.items()}; own_ = None
            def W(pt):
                if own_ is not None and pt not in own_:
                    sm[pt] = list(sm[pt]); own_.add(pt)
                return sm[pt]
            k = 0
            def mark(pt, t, before):
                nonlocal k
                k += 1
                M = dict(t=('M', p, n, k), op=0, b8=0x1b, b9=0, b12=0, mk=None, src=[], dst=[], _c=True)
                sts = W(pt)
                if t is None:
                    index = max(len(sts) - 1, 0)
                    if num.get(pt) == 65535:
                        terminal = next((i for i in reversed(range(len(sts))) if sts[i]['b9'] & 1), None)
                        if terminal is not None and sts[terminal]['op'] == 0x10:
                            index = terminal
                    sts.insert(index, M); return
                i = next((x for x, st in enumerate(sts) if st['t'] == t), None)
                if i is not None: sts.insert(i if before else i + 1, M)
            for t, ws, (pt, i) in walk:
                if w in ws and pt is not None: mark(pt, t, False)
            if w in rmk:
                byn = collections.defaultdict(list)
                for pt in order: byn[num[pt]].append(pt)
                for x in rmk[w]:
                    if x[0] == 'start':
                        for pt in byn.get(x[1], ()):
                            M = dict(t=('R', p, n, x), op=0, b8=0x1b, b9=0, b12=0, mk=None, src=[], dst=[], _c=True)
                            W(pt).insert(0, M)
                    elif x[0] == 'end':
                        for pt in byn.get(x[1], ()): mark(pt, None, True)
                    elif x[0] == 'pstart':   # STEP2_PSEUDOMK: a pseudo record's own statement list
                        if x[1] in sm:
                            W(x[1]).insert(0, dict(t=('R', p, n, x), op=0, b8=0x1b, b9=0, b12=0, mk=None, src=[], dst=[], _c=True))
                    elif x[0] == 'pend':
                        if x[1] in sm: mark(x[1], None, True)
                    else:   # an edge marker: at the source's end when it has one successor, else the target's start
                        for pt in byn.get(x[1], ()):
                            if (x[1] == 65535 and os.environ.get('STEP2_EDGESRC', '1') == '1'
                                    and not any(num.get(y, 65535) == x[2] for y in succ.get(pt, ()))):
                                # STEP2_EDGESRC (bf2 r5): an edge marker whose source is a pseudo block (65535) goes
                                # only into the edge blocks that lead to its target; byn[65535] is every edge block of
                                # the function, and the end marker went into all of them with one successor (battle_fight
                                # pass 43: the region start of the pseudo record before b215 became ('edge', 65535, 215)
                                # and cut const 0#3a3 in its edge block 0x1201650 between b246 and b308; the trace
                                # keeps #25 [234..439] whole)
                                continue
                            if len(succ.get(pt, ())) == 1: mark(pt, None, True)
                            elif os.environ.get('STEP2_EDGEMK', '1') == '1':
                                # STEP2_EDGEMK (ef2 r90): the marker goes on the edge itself: into the edge block (a
                                # pseudo record, 65535) between source and target when the source has one, else the
                                # target's start, and only a target that is the source's successor (byn[65535] is
                                # every pseudo block). diplomacy_check pass 11: ?DiploScratchFA3C#38's edge 215 -> 221
                                # marker sat at b221's start and cut the run 210 / 214 -> 221 the trace keeps (#153
                                # [168, 210, 214, 215, 221]); the trace's 0x10725518 / 0x10725570 markers are in 65535
                                for qt in succ.get(pt, ()):
                                    nq = num.get(qt, 65535)
                                    if nq == x[2] or (nq == 65535 and x[2] != 65535 and any(num.get(y) == x[2] for y in succ.get(qt, ()))):
                                        if nq == 65535:
                                            # This is an existing edge block:
                                            # cut after its old reloads, before
                                            # the edge jump. A top marker would
                                            # let those reloads revive the run.
                                            mark(qt, None, True)
                                        else:
                                            W(qt).insert(0, dict(t=('R', p, n, x), op=0, b8=0x1b, b9=0, b12=0, mk=None, src=[], dst=[], _c=True))
                            else:
                                for qt in byn.get(x[2], ()):
                                    W(qt).insert(0, dict(t=('R', p, n, x), op=0, b8=0x1b, b9=0, b12=0, mk=None, src=[], dst=[], _c=True))
            if w in rbare and rbare[w] and os.environ.get('STEP2_BARE', '1') == '1':
                # 0x1074d2e5: in a visited block with no region the partition walks the statements itself and puts a
                # single marker before the use that finds no register left (modelled as the per-web placer's
                # statement rule run on that block alone)
                own = self._owner(p)
                regof = lambda o: self._regof(own, o)
                bo = [pt for pt in order if num[pt] in rbare[w]]
                swt = _TaggedStm(sm)
                if os.environ.get('STEP2_BARERULE', '1') == '1':
                    mk = bare_rule(wid, rcls.get(w) or self._class(w), bo, swt, T0, regof, flags=self._pwflags(w, p))
                else:
                    mk = perweb_rule(wid, self._class(w), bo, swt, {}, T0, lambda st: st.get('_c'), flags=0, regof=regof)
                for kind, pt, t in mk:
                    if kind in ('pm1', 'pm3'): mark(pt, t, True)
            # a web the region partition cuts gets its markers from the regions only (and the bare-block rule): the
            # per-web placer is the other path, not an addition (g1c: diplomacy_check 1955 -> 2039/3416, draw_map twins
            # 20 -> 22 with served outcomes unchanged; STEP2_RPW=1 restores both)
            if w in starved and not (w in rmk and os.environ.get('STEP2_RPW', '0') == '0'):
                own = self._owner(p)
                regof = lambda o: self._regof(own, o)
                swt = _TaggedStm(sm)
                carries0 = lambda st: st.get('_c') or (tw is not None and st['mk'] is not None and has(st, tw))
                po = order
                if os.environ.get('STEP2_PWOWN', '1') == '1' and getattr(self, '_stm_own', None):
                    # the placer walks the blocks of its own re-split's list only: a successor outside it is no block
                    # to push (draw_map pass 9, tmp3c8#1e: b18's successor b19 is in no record of that re-split; the
                    # model's list, filled from other re-splits, walked 19 -> 21 -> 23 with ebx free and lost the
                    # trace's pm1 at b23; ef r87). Suite: draw_map prefix 67 -> 82, PREFIX 1128 -> 1143, but final
                    # 2420 -> 2412 (battle_fight 614 -> 608, order_veh 477 -> 475, tour 144 -> 143): rejected then.
                    # On since ef2 r90: with RGCLS / EDGEMK / REMCUT the suite gains, 2569 -> 2577 (draw_map prefix
                    # 67 -> 82, order_veh 514 -> 523, goody_box 250 -> 249). STEP2_PWOWN=0 restores
                    po = [pt for pt in order if pt in self._stm_own]
                mk = perweb_rule(wid, self._class(w), po, swt, succ, T0, carries0, flags=self._pwflags(w, p), regof=regof)
                for kind, pt, t in mk:
                    mark(pt, t if kind in ('pm1', 'pm3') else None, True)
                self.events.append((p, 'perweb', w, [(k_, num[pt]) for k_, pt, t in mk]))
            carries = lambda st: st.get('_c') or (tw is not None and st['mk'] is not None and has(st, tw))
            av = os.environ.get('STEP2_AVAND', '')
            ro = order
            if os.environ.get('STEP2_RSOWN', '0') == 'batch':
                # (variant) the splitter's block list 0x10723b3e: the blocks whose +0x48 set meets the batch, read as
                # the blocks where a batch web is referenced (32-web packing ignored)
                if getattr(self, '_bblk', (None,))[0] != (p, id(walk)):
                    allts = set()
                    for x in webs: allts |= set(self.tuples(x, p))
                    self._bblk = ((p, id(walk)), {pt for pt in order if any(st['t'] in allts for st in stm[pt])})
                ro = [pt for pt in order if pt in self._bblk[1]]
            elif os.environ.get('STEP2_RSOWN', '0') == '1' and getattr(self, '_stm_own', None):
                # STEP2_RSOWN (ef2 r90): the piece builder's dataflow runs over the blocks of its own re-split's list
                # only (a block outside it contributes nothing): tour pass 2, const 0#df: the pass-2 re-split walks 97
                # blocks, none of b66-107, so the loop back edge 202 -> 66..107 -> 108 delivers nothing and the trace
                # reloads on the edge (#c7 [108..171, edge], #ca [192, 200]); the model's list, filled from the pass-1
                # re-split, joined [192, 200] to [108..171] around the loop
                ro = [pt for pt in order if pt in self._stm_own]
                if os.environ.get('STEP2_RSOWN_REFS', '0') == '1':
                    # (variant) plus the blocks where the web itself is referenced
                    refd = {pt for pt in order if any(o['kind'] == 1 and o['ck'] == 2 and o.get('cid') == wid
                                                      for st in sm.get(pt, ()) for o in st['src'] + st['dst'])}
                    ro = [pt for pt in order if pt in self._stm_own or pt in refd]
            if os.environ.get('STEP2_RSLIVE', '1') == '1' and getattr(self, 'L', None) is not None:
                # STEP2_RSLIVE (em): the piece builder's dataflow runs over the blocks the web is live in by the
                # trace's weighting before this re-split (and the blocks that reference it, and edge blocks); a block
                # outside contributes nothing (enemy_move pass 9, _veh_id#a9: live in b2037 but not b2038/2039, which
                # lead to its b2640 uses; the model's run from the b2036 use crossed them and joined the main piece,
                # the trace sends the b2036 and b2042 uses to memory). A narrower form of STEP2_RSOWN, which order_veh
                # refutes (1204 -> 507 equal). No-edit replays from serve 0: order_veh 1204/1204, base_build first 156
                # (equal 560 -> 566), enemy_strategy 589 (equal 599 -> 617), enemy_move 328 -> 476
                x0_ = self.L.web(w, p - 1)
                if x0_:
                    sp_ = {b for b in x0_[1]['live'] if b is not None} | {b for b, t, kd in x0_[1]['refs']}
                    refd_ = {pt for pt in ro if any(o['kind'] == 1 and o['ck'] == 2 and o.get('cid') == wid
                                                    for st in sm.get(pt, ()) for o in st['src'] + st['dst'])}
                    ro = [pt for pt in ro if num.get(pt) == 65535 or num.get(pt) in sp_ or pt in refd_]
            # the blocks a web's run can see: its rewritten references, the inserted markers and the traced marker
            # statements (`carries`); every other block is transparent (STEP2_COW, px r13)
            hot = (own_ | self._mkblocks(stm, tw)) if own_ is not None else None
            m = run_start(wid, ro, sm, succ, carries, avand=(av == 'all' or (av == 'const' and w.startswith('const '))), hot=hot)
            got = self._pieces(w, wid, m, sm, order, num, p, carries, hot=hot)
            self.events.append((p, 'pieces', w, [(pc['label'], sorted(pc['R']), sorted(pc['L'])) for pc in got]))
            out += got
        return out

    def _defer_def(self, lb, p):
        """STEP2_DEFERMODEL: the record of web lb's definition tuple among every re-split's records (the tuple is one
        of lb's; its destination operand carries lb's name: the record can predate the cut that made lb, so the web
        id there is the parent's), or None"""
        if not hasattr(self, '_drecs'):
            self._drecs = {}
            for s in self.s2['serves']:
                for (b, ptr), sts in (s['stm'] or {}).items():
                    for st in sts:
                        if st['dst']: self._drecs.setdefault(st['t'], st)
        if '#' not in lb or is_cut(lb): return None
        for t in self.tuples(lb, p):
            st = self._drecs.get(t)
            if st and any(o.get('label') and name_of(o['label']) == name_of(lb) for o in st['dst']): return st
        return None

    def _walk_fwd(self, w, p):
        """STEP2_WALKFWD: the undecided alive candidates a register serve of w forwards away"""
        out = []
        tw = set(self.tuples(w, p)); nw = name_of(w)
        for c in sorted(self.alive):
            if c == w or c in self.decided or '#' not in c or is_cut(c) or c.startswith('const ') or c.startswith('?'): continue
            observed_flags = [f for q, f in self.pf.get(c, ()) if q <= p]
            # The range walk rejects flag 0x400 before collecting a copy.
            # Weight-pass observations precede every serve and also cover
            # candidates that are never picked. A later pick cannot establish
            # this collection gate at pass entry.
            collection_flags = self._flags_before_pass(c, p)
            if collection_flags is not None and collection_flags & 0x400:
                continue
            fl = observed_flags or [f for q, f in self.pf.get(c, ())]
            if fl and fl[-1] & 0x1000000: continue
            st = self._defer_def(c, p)
            if st is None or st['op'] != 18: continue
            nd = sum(1 for t in self.tuples(c, p) if (self._drecs.get(t) or {}).get('dst') and
                     any(o.get('label') and name_of(o['label']) == name_of(c) for o in self._drecs[t]['dst']))
            if nd != 1: continue
            srcs = [o for o in st['src'] if o['fl'] & 0x20]
            if not srcs or any(o.get('ck') != 2 or o['fl'] & 0x1000 or not o.get('label') for o in srcs): continue
            webs = {name_of(o['label']) for o in srcs}
            if webs != {nw} or st['t'] not in tw and not any(name_of(o['label']) == nw for o in srcs): continue
            if os.environ.get('STEP2_FWDLIVE', '1') == '1' and getattr(self, 'L', None) is not None:
                # STEP2_FWDLIVE (em): the copy is forwarded only where the walked piece is still live at every use
                x_ = self.L.web(c, p - 1); dead = False
                for b_, t_, kd_ in (x_[1]['refs'] if x_ else ()):
                    if kd_ != 'u' or t_ == st['t']: continue
                    ptr_, i_ = self.locate(t_, b_)
                    if ptr_ is None: continue
                    if i_ == 0:
                        _, lin_, _ = self.web_live(w, p)
                        if ptr_ not in lin_: dead = True; break
                    elif not self.live_after(w, p, ptr_, i_ - 1): dead = True; break
                if dead:
                    self.__dict__.setdefault('_fwno', set()).add(c); self.events.append((p, 'fwdlive', c, w)); continue
            if os.environ.get('STEP2_FWDONE', '1') == '1' and len(srcs) != 1:
                # STEP2_FWDONE (bf2): the walked web as two source operands (`[x + x]`-like address) is not forwarded
                # (base_build pass 19: tmp3980#3bc, tmp3a18#3d0, tmp3a6b#3d9 = k + _l_2c + _l_2c, served at passes
                # 50 / 37 / 22; the one-operand copies of the suite are forwarded)
                continue
            if os.environ.get('STEP2_FWDBLOCK', '1') == '1' and not any(o.get('label') == w for o in srcs):
                # STEP2_FWDBLOCK (bf2): a copy whose source is another web of the walked name (an earlier piece's
                # label) is forwarded only when its uses are all in its definition's block (enemy_strategy pass 5:
                # tmp1a41#1d6 = k + _region#66, def b302, use b306, by _region#3d: served at pass 36; tmp1e85#204 =
                # k + _j#91, all in b870, by _j#8e: forwarded; base_build tmp2fc3#2c4 / tmp2e08#2bc, used across two
                # blocks, have the walked web itself as source and are forwarded)
                x_ = self.L.web(c, p - 1)
                bd = {b for b, t, kd in (x_[1]['refs'] if x_ else ()) if t == st['t']}
                if any(b not in bd for b, t, kd in (x_[1]['refs'] if x_ else ()) if kd == 'u'):
                    self.__dict__.setdefault('_fwno', set()).add(c); continue
            if c in getattr(self, '_fwno', ()) and os.environ.get('STEP2_FWDONCE', '0') == '1':
                # STEP2_FWDONCE (bf2, a fit, off by default: one case): a copy one walk declined is not collected by a
                # later walk (tmp1a41#1d6, declined at pass 5, has flag 0x400 at its pass-36 pick; forwarded at pass
                # 23 by _region#66 the model left the trace; =1 moves enemy_strategy's first divergence 458 -> 589).
                # The decline's flag write is not traced: no second observable yet
                continue
            out.append(c)
        return out

    def _defer(self, lb, p):
        """STEP2_DEFERMODEL (ef5 r100): the 0x1072096b pre-check 0x107683e3 predicted instead of the trace's 'chkr'
        outcome. A pick without flag 0x400 (+4) and without 0x1000000 whose one definition D ([c+0x38]) has its sources
        (operand +0x10 & 0x20) walked by 0x1076835b: each must be a candidate symbol (kind 2) and not a last use
        (+0x10 & 0x1000), else 0; out = 1 when every source web already has a register ([sym+0x10]). out == 1 needs
        flag 0x2000; out == 0 needs every source candidate to weigh > 0 ([+0x3c]) and requeues c behind them. The cost
        0x10768571 is unread: it is taken as nonzero for exactly one source web (suite, fid6g: 10/10 deferred have one
        source web; control_turn tmp7b2#17/#15, 0x2002 with two registered sources, are not deferred). Fits all 22
        suite picks without 0x400 / 0x1000000 with benefit > 0."""
        fl = [f for q, f in self.pf.get(lb, ()) if q <= p] or [f for q, f in self.pf.get(lb, ())]
        if not fl or fl[-1] & 0x400 or fl[-1] & 0x1000000: return False
        f = fl[-1]
        st = self._defer_def(lb, p)
        if st is None: return False
        srcs = [o for o in st['src'] if o['fl'] & 0x20]
        if not srcs: return False
        if any(o.get('ck') != 2 or o['fl'] & 0x1000 or o.get('cid') is None for o in srcs): return False
        webs = {(name_of(o['label']) if o.get('label') else None, o['cid']) for o in srcs}
        if len(webs) != 1: return False
        def pieces(nm, cid):
            return [w for w in set(self.alive) | set(self.decided) if '#' in w and name_of(w) == nm and
                    (is_cut(w) or T_label_id(w) == cid)]
        out = 1
        for nm, cid in webs:
            if not any(self.reg.get(w) for w in pieces(nm, cid) if w in self.decided): out = 0
        if out and not f & 0x2000: return False
        if not out:
            for nm, cid in webs:
                if not any((self.benefit(w, p) or 0) > 0 for w in pieces(nm, cid) if w not in self.decided): return False
        return True

    def benefit(self, lb, p):
        """Predict.benefit, except for a label the trace serves at a later pass than p: its weighting at or before p
        (the served benefit is the one of its last weighting; diplomacy_check _faction#2c: 0 at its pass-25 serve, > 0
        at the pass-1 weighting, so the walk post-pass 0x10724f3c drops it from the pass-1 batch as traced; g1d r1)"""
        twin = lb in getattr(self, '_ben_new', {}) and not is_cut(lb) and os.environ.get('STEP2_TWINBEN', '1') == '1'
        if (lb not in getattr(self, '_ben_new', {}) or twin) and os.environ.get('STEP2_BENPASS', '1') == '1':
            i = self.F.lab2i.get(lb)
            if i is not None:
                # a label picked several times (flagged revisits, reused ids): its pick in this pass when there is one
                # (diplomacy_check pass 43: const 4#74 weighs 2 at its -1063 revisit, -13 at its first pick)
                if not hasattr(self, '_picks'):
                    self._picks = collections.defaultdict(list)
                    for k, s_ in enumerate(self.S): self._picks[s_['label']].append(k)
                same = [k for k in self._picks[lb] if self.S[k]['npass'] == p]
                if same and os.environ.get('STEP2_BENPICK', '1') == '1':
                    return self.S[same[0]]['benefit'] + self.d['dben'].get(i, 0)
            if twin: return Predict.benefit(self, lb, p)
            if i is not None and self.S[i]['npass'] > p:
                ix = getattr(self, '_benix', None)
                if ix is None:   # Predict.benefit's index of the passes whose blocks reference a label
                    ix = self._benix = collections.defaultdict(list)
                    for q in sorted(self.F.passes):
                        seen = set()
                        for b in self.F.passes[q]:
                            for l in b['R']:
                                if l not in seen: seen.add(l); ix[l].append(q)
                qs = [q for q in ix.get(lb, ()) if q <= p]
                if qs:
                    return sum(b['ben'].get(lb, 0) for b in self.F.passes[max(qs)]) + self.d['dben'].get(i, 0)
        return Predict.benefit(self, lb, p)

    def _pick(self, lb, av, nb, p):
        i = self.F.lab2i.get(lb)
        if self.dpcopy:
            mine = None
            for w, R, r in self.dpcopy:
                if (lb == w or lb.startswith(w + '@')) and r in av:
                    if mine is None:
                        mine = set(self._made[lb]['R']) if lb in self._made else {b for b, t, kd in (self.L.web(lb, p - 1) or (0, {'refs': ()}))[1]['refs']}
                    if mine & set(R):
                        # the added copy: own preference 1 for r (Predict._pick: sc[r] -= own); with no other notes it
                        # wins the class-order tie
                        self._xown = {r: 1}
                        try: return self._pick_un(lb, av, nb, p)
                        finally: self._xown = None
        return self._pick_un(lb, av, nb, p)

    def _pick_un(self, lb, av, nb, p):
        i = self.F.lab2i.get(lb)
        if lb not in self.dunnote or i is None: return self._pick0(lb, av, nb, p)
        t = self.S[i]; sc = collections.Counter(t.get('score') or {}); own = dict(t['own']); nbs = []
        for kind, who, r, v in t['nb']:
            if who in self.dunnote[lb]: sc[r] -= v * (100 if kind == 'one' else 1)
            else: nbs.append((kind, who, r, v))
        for w in self.dunnote[lb]:
            if w.startswith('@own:') and w[5:] in own: sc[w[5:]] += own.pop(w[5:])
            elif w.startswith('@copy:'): r = w[6:]; own[r] = own.get(r, 0) + 1; sc[r] -= 1   # an added copy (ef r87)
        self.S[i] = dict(t, score=dict(sc) if t.get('score') is not None else None, own=own, nb=nbs)
        try: return self._pick0(lb, av, nb, p)
        finally: self.S[i] = t

    def _pick0(self, lb, av, nb, p):
        """Predict._pick; for a piece the trace served, a neighbour newly down to one register only counts when the
        trace's own set for it at that serve was larger: one the trace logged with the same single register and did
        not note is not counted by the scoring (diplomacy_check tmp10cd#151, pass 3: four ?DiploScratch globals at
        {esi}, no note, esi taken; g1d r1; STEP2_ONENEW=0 restores)"""
        i = self.F.lab2i.get(lb)
        if os.environ.get('STEP2_ONENEW', '1') != '1' or i is None or self.S[i].get('score') is None or not self.S[i]['reg']:
            return Predict._pick(self, lb, av, nb, p)
        noted = {who for kind, who, r, v in self.S[i]['nb']}
        keep = []
        for w in nb:
            if w in noted or w in self.decided: keep.append(w); continue
            sv = self.serves[i] if i < len(self.serves) else None
            tl = None
            for k in range(i, -1, -1):   # the trace's set for w just before serve i
                if w in self.serves[k]['webs']:
                    tl = set(self.serves[k]['left'][w]) | ({self.serves[k]['reg']} if k == i and self.serves[k]['reg'] else set())
                    break
            if tl is not None and len(tl) == 1 and self._rem(w, p) == tl: continue
            keep.append(w)
        return Predict._pick(self, lb, av, keep, p)

    def _tieid(self, lb):
        """the order at equal priority and tie key (STEP2_TIEID, ef r87): a batch enters the worklist in ascending id
        and an equal entry goes in front of the ones already there, so the later insertion is served first and inside
        one insertion the higher id (idsim rule 6). pixel_to_tile pass 7: sym23#26, #24, #23 at priority 10, key 22
        (the pass-6 cut's pieces). A model-made piece has no id: its place in the cut's piece list stands in (pieces
        are created in ascending parent id)"""
        if os.environ.get('STEP2_TIEID', '1') != '1': return ()
        b, k = self._ins.get(lb, (0, 0))
        if lb not in self._ins and os.environ.get('STEP2_TIEINS', '1') == '1':
            # STEP2_TIEINS (px r16): a trace piece the stepping did not insert keeps the trace's own insertion (the last
            # s2['ins'] pass up to the stepped pass), on the same scale as the stepped pieces (the pass they enter):
            # base_build from pass 69, tmp24ff#455 (inserted at 6) and #460 (at 4), priority 16, key 41: the later
            # insertion is served first, as the trace does at pass 87; both stood at 0 and the higher id #460 went first
            q = [x for x in (self.s2.get('ins') or {}).get(lb, ()) if x <= getattr(self, '_curp', 10 ** 9)]
            if q: b = max(q)
        if is_cut(lb) or '#' not in lb: return (-b, -k)
        try: return (-b, -T_label_id(lb))
        except ValueError: return (-b, -k)

    def _key(self, lb):
        """the worklist tie-break ([cand+0x40]) at equal priority: a label the trace served has its own key (draw_map
        current source, pass 4: local17#16 key 131 before _damage#23 key 103 at priority 46; the name's first key,
        228 for _damage, put _damage#23 first and starved local17#16; g1d r1); otherwise its name's"""
        if os.environ.get('STEP2_OWNKEY', '1') == '1':
            j = self.F.lab2i.get(lb)
            if j is not None and self.S[j].get('key') is not None and not is_cut(lb): return self.S[j]['key']
            if j is None and os.environ.get('STEP2_KEYEST', '1') == '1' and '#' in lb and not is_cut(lb) \
                    and not lb.startswith('const ') and not lb.startswith('?'):
                k = self._keyest(lb)
                if k is not None: return k
        return self.keyof.get(self.name(lb), 0)

    def _defpos(self, lb):
        """[((block number, record), index)] of a trace web's definitions in the earliest statement record of each block"""
        x = self.L.web(lb, 0)
        if not x: return []
        if not hasattr(self, '_tpos0'):
            # one record per block number: the earliest re-split's (positions independent of the stepped pass)
            self._tpos0 = {}; got = set()
            for si, s in enumerate(self.s2['serves']):
                for b, ptr, T, sc in (s['blocks'] or ()):
                    if (b, ptr) in got: continue
                    got.add((b, ptr))
                    for i, st in enumerate(s['stm'].get((b, ptr), ())):
                        self._tpos0.setdefault(st['t'], (b, ptr, i))
        out = []
        for b, t, kd in x[1]['refs']:
            if kd != 'd': continue
            y = self._tpos0.get(t)
            if y is not None and y[0] == b: out.append(((y[0], y[1]), y[2]))
        return out

    def _keyest(self, lb):
        """STEP2_KEYEST (px r15): the tie key of a web the trace never served. The key is the ordinal of the defining
        tuple in the liveness walk 0x1071732f (blocks in list order, a block's tuples from last to first), so inside one
        block a later definition has a smaller key. The name's key (another web's) stood in: base_build pass 33,
        tmp304f#2d3 (defined in b1963 at index 8) took #2d4's 9859 and was served before _i#143 (b1963 index 2, key
        9656), where the trace serves _i#143 and cuts #2d3 in that re-split's batch. A served web defined in the same
        block (nearest index) gives the estimate key - (index difference); None when there is none"""
        ck = self.__dict__.setdefault('_kest', {})
        if lb in ck: return ck[lb]
        if not hasattr(self, '_kdef'):
            self._kdef = collections.defaultdict(list)
            for s in self.S:
                l_ = s['label']
                if s.get('key') is None or is_cut(l_) or l_.startswith('const ') or l_.startswith('?'): continue
                for b, i in self._defpos(l_): self._kdef[b].append((i, s['key']))
        best = None
        if os.environ.get('STEP2_KEYBLK', '1') == '1':
            # STEP2_KEYBLK (px r16): a web defined in several blocks takes its key from one of them only; a block
            # whose served webs agree on key + index (two or more) is such a key block, the others are not
            # (base_build pass 82: b417, _i#13b 2138 @1, tmp3aed#3e9 2137 @2, tmp3aa7#3e1 2134 @5, all 2139; b406
            # gives 2140 / 2143 / 2137. tmp3aeb#3e8 (b417 @3) is 2136, served after tmp3aed#3e9 as the trace does;
            # the nearest-index rule read b406 and gave 2138)
            for b, i in self._defpos(lb):
                c = collections.Counter(k2 + i2 for i2, k2 in self._kdef.get(b, ()))
                if not c: continue
                C, n = c.most_common(1)[0]
                if n >= 2 and (best is None or n > best[0]): best = (n, C - i)
            if best is not None:
                ck[lb] = best[1]
                return ck[lb]
        for b, i in self._defpos(lb):
            for i2, k2 in self._kdef.get(b, ()):
                d = abs(i - i2)
                if best is None or d < best[0]: best = (d, k2 - (i - i2))
        ck[lb] = best[1] if best else None
        return ck[lb]

    def _twin_free(self, tw):
        """a trace label a predicted piece may take: not taken by this cut, and either a web this cut removes (the
        compiler reuses a cut web's id for a piece of the same name: draw_map _draw_type#2a at pass 16, const 0#8 at
        pass 7; STEP2_TWINREUSE=1, off by default: neutral on draw_map) or no live, decided or predicted piece"""
        if tw in getattr(self, '_taken', ()): return False
        if (tw, getattr(self, '_cutp', -1)) in getattr(self, '_reuse', ()) and tw not in self.alive and tw not in self.decided:
            return True   # STEP2_REUSECUT: the trace cut the label's earlier web; the id is free again
        if os.environ.get('STEP2_TWINREUSE', '0') == '1':
            if tw in getattr(self, '_cutting', ()): return True
            # an id freed by an earlier cut (the model's, or the trace's before the stepping: getattr _cutq) is free
            # again once nothing alive holds it (draw_map const 0#9 [92..117] at pass 2)
            if tw not in self.alive and (tw in getattr(self, '_cutall', ()) or tw in getattr(self, '_cutq0', ())): return True
        return tw not in self.decided and tw not in self.alive and tw not in self._made

    def _slot(self, name, key, val=None):
        """a cache derived from a statement-list object (STEP2_STMMEMO keeps one per pass): keyed by the objects'
        identity, holding them so the ids stay theirs"""
        d = self.__dict__.setdefault(name, {})
        k = tuple(map(id, key)) if isinstance(key, tuple) else id(key)
        if val is None:
            x = d.get(k)
            return None if x is None else x[1]
        d[k] = (key, val); return val

    def _slot_pos(self, order):
        pos = self._slot('_slot_posd', order)
        if pos is None: pos = self._slot('_slot_posd', order, {x: n for n, x in enumerate(order)})
        return pos

    def _mkblocks(self, stm, tw):
        """the blocks of a statement-list object with a traced marker statement carrying web id tw (`carries`)"""
        if tw is None: return set()
        c = self._slot('_slot_mkb', stm)
        if c is None:
            c = self._slot('_slot_mkb', stm, (stm, [(b, st) for b, sts in stm.items() for st in sts if st['mk'] is not None], {}))
        if tw not in c[2]:
            c[2][tw] = {b for b, st in c[1] if has(st, tw)}
        return c[2][tw]

    def _tix(self, stm, order):
        """per statement-list object: tuple -> the blocks holding it, in list order (a tuple can sit in two blocks)"""
        c = self._slot('_slot_tix', (stm, order))
        if c is None:
            d = collections.defaultdict(list)
            for ptr in order:
                for st in stm.get(ptr, ()):
                    if not d[st['t']] or d[st['t']][-1] != ptr: d[st['t']].append(ptr)
            c = self._slot('_slot_tix', (stm, order), (stm, order, d))
        return c[2]

    def _last_st(self, sm, stm, order, t):
        """the statement of tuple t that a {t: st} map over sm in list order keeps (its last occurrence)"""
        ps = self._tix(stm, order).get(t)
        if not ps: return None
        for st in reversed(sm.get(ps[-1], ())):
            if st['t'] == t: return st
        return None

    def _pieces(self, w, wid, m, sm, order, num, p, carries, hot=None):
        """The run_start components as pieces, grouped by each reference's run.

        hot (STEP2_COW) names the blocks that can hold references or carrying
        markers. Other blocks are transparent and only join their pieces.
        """
        if os.environ.get('STEP2_DOMAIN_AUDIT', '0') == '1' and self._stm_own is not None:
            excluded = outside_reference_blocks(wid, self._stm_own, sm, order, num)
            if excluded:
                for block in excluded:
                    block['snapshot'] = self._stm_sources.get(block['pointer'])
                self.events.append((p, 'outside-domain', w, excluded))
        stm0, succ_ = self.stm_at(p)[:2]
        piece = m['piece']; ain = m['availin']; aout = m['availout']
        par = {}
        def find(x):
            while par.setdefault(x, x) != x: x = par[x]
            return x
        def union(a, b_): par[find(a)] = find(b_)
        comp = {}   # tuple -> component key
        local = 0
        mine = lambda o: o['kind'] == 1 and o['ck'] == 2 and o['cid'] == wid
        for ptr in order:
            sts = sm.get(ptr, ()) if hot is None or ptr in hot else ()
            cur = piece.get((ptr, 'in')) if ptr in ain else None
            for i, st in enumerate(sts):
                if not st['b9'] & 1:
                    if st['b8'] == 0x1b and carries(st): cur = None
                    continue
                uses = [o for o in st['src'] if mine(o)]
                defs = [o for o in st['dst'] if mine(o)]
                full = [o for o in defs if not o['fl'] & 0xf]
                if uses and cur is None:
                    k = next((k for b_, k, t in m['starts'] if b_ == ptr and t == st['t']), 'mem')
                    if k == 'exit': cur = piece.get((ptr, 'out'), ('x', ptr))
                    elif k == 'new': local += 1; cur = ('n', local)
                if full and (cur is None or not uses):
                    local += 1; cur = ('d', local)
                if cur is not None and (uses or defs):
                    comp[st['t']] = cur
            if cur is not None and ptr in aout and (ptr, 'out') in piece:
                union(cur, piece[(ptr, 'out')])
        comp = {t: find(c) for t, c in comp.items()}
        edgec = {find(piece[(b_, 'in')]) for p_, k_, b_ in m['starts'] if k_ == 'edge' and (b_, 'in') in piece}
        groups = collections.OrderedDict()
        for t, c in comp.items():
            groups.setdefault(c, []).append(t)
        x = self.L.web(w, p - 1)
        refs = x[1]['refs'] if x else []
        if os.environ.get('STEP2_REFREMAP', '1') == '1':
            # STEP2_REFREMAP (ef5 r100): a weight-pass reference whose tuple no current record gives to this web
            # (an earlier commit rebuilt or repurposed the statement) is the block's unclaimed current reference
            # of the same kind, in order
            # (diplomacy_check pass 24, tmp9ee#a9: the uses in b463 / b477 are 14560352 / 15076452 in the weight
            # pass, 13639796 / 13627308 in the records; the model dropped [461] as a lone use and left 477 out of
            # [478, 486]; the trace cuts #5b [461, 463] and #e8 [477, 478, 486]). Tuple storage is reused: the old
            # addresses now name stores in b394 / b396, so the test is per block
            cur_t = {}; allt = set()
            rb = {b_ for b_, t, kd in refs}
            for ptr in order:
                if hot is not None and ptr not in hot:
                    if num[ptr] in rb: allt.update((num[ptr], st['t']) for st in sm.get(ptr, ()))
                    continue
                for st in sm.get(ptr, ()):
                    allt.add((num[ptr], st['t']))
                    if not st['b9'] & 1: continue
                    if any(mine(o) for o in st['src']): cur_t.setdefault((num[ptr], 'u'), []).append(st['t'])
                    if any(mine(o) for o in st['dst']): cur_t.setdefault((num[ptr], 'd'), []).append(st['t'])
            have = {t for b_, t, kd in refs}
            free = {k: [t for t in v if t not in have] for k, v in cur_t.items()}
            present = {(b_, t, kd) for (b_, kd), ts in cur_t.items() for t in ts}
            nr = []
            for b_, t, kd in refs:
                kind = 'd' if kd == 'd' else 'u'
                # Tuple storage can still exist in the block after being
                # reused for another web or reference kind. Presence alone
                # does not preserve this web's old weighting reference.
                if ((b_, t) not in allt or (b_, t, kind) not in present) and free.get((b_, kind)):
                    t = free[(b_, kind)].pop(0)
                nr.append((b_, t, kd))
            refs = nr
        if os.environ.get('STEP2_RECKIND', '1') == '1':
            # a definition the current records no longer give the web (an earlier commit rewrote its two-address
            # tuple's destination into a temporary and a store: diplomacy_check pass 2, _faction_history#30's `+=` in
            # b29, k1 <- k5, #30, k1 then k2 <- k1; the pass-3 piece #11 weighs the use only, prio 32; g1g r1)
            hasd = {}
            if hot is None:
                for ptr in order:
                    for st in sm.get(ptr, ()):
                        hasd[st['t']] = hasd.get(st['t'], False) or any(mine(o) for o in st['dst'])
            else:
                # a mine() destination sits only in a rewritten (hot) block; elsewhere a tuple's presence gives False
                tix = self._tix(stm0, order)
                for ptr in order:
                    if ptr not in hot: continue
                    for st in sm.get(ptr, ()):
                        hasd[st['t']] = hasd.get(st['t'], False) or any(mine(o) for o in st['dst'])
                for b_, t, kd in refs:
                    if kd == 'd' and t not in hasd and t in tix: hasd[t] = False
            refs = [r_ for r_ in refs if not (r_[2] == 'd' and hasd.get(r_[1]) is False)]
        xtra = {}
        if os.environ.get('STEP2_REMAT', '1') == '1':
            # rematerialized definitions (0x1074c92b, g1e r1): the commit of a re-split clones a cut web's single
            # register-only definition in front of its uses in other blocks; the clones are no weight-pass reference
            # of the web or of the definition's source webs, but the pieces are cut around them (diplomacy_check
            # pass 2: tmpf22 = op12(k5, tmp9a0) in b244 / b339; the trace's tmp9a0#96 and tmpf22#15d)
            cl = self._clones(p); seen = {t for b, t, kd in refs}; extra = []
            if hot is None:
                sm_op = {st['t']: st['op'] for ptr in order for st in sm.get(ptr, ())}
            else:
                sm_op = None
            for ptr in order:
                if hot is not None and ptr not in hot: continue
                for st in sm.get(ptr, ()):
                    if st['t'] in cl and st['t'] not in seen and st['t'] in comp:
                        if any(mine(o) for o in st['dst']): extra.append((num[ptr], st['t'], 'd'))
                        if any(mine(o) for o in st['src']): extra.append((num[ptr], st['t'], 'u'))
            extra = list(dict.fromkeys(extra))
            if extra: refs = list(refs) + extra
            if sm_op is None:
                sm_op = {t: (lambda st_: st_['op'] if st_ is not None else 0)(self._last_st(sm, stm0, order, t)) for b, t, kd in extra}
            xtra = {t: sm_op.get(t, 0) for b, t, kd in extra}
        tref = self.trefs(w, p)
        # trace reference weights per tuple: the tracecorpus refs of a block, loads aside, zipped with the log's refs
        wt = {}; loads = collections.defaultdict(list)
        byb = collections.defaultdict(list)
        for b, t, kd in refs: byb[b].append(t)
        for b, xs in tref.items():
            ys = [y for y in xs if y[2] not in (355, 356)]
            for t, y in zip(byb.get(b, []), ys): wt.setdefault(t, []).append(y)
            loads[b] = [y for y in xs if y[2] in (355, 356)]
        nm = name_of(w)
        def reloaded(ts):
            # a reload an earlier re-split put in front of the use defines the run: the piece is a reload and a use,
            # not a lone use that goes to memory (draw_map current source, pass 14: _draw_type#5a's [101] and [106]
            # pieces; g1d r1; the older same-block guess measured draw_map +3, diplomacy_check -14).
            # STEP2_RELOADPIECE=1 now requires component membership, including across block boundaries; still opt-in.
            if os.environ.get('STEP2_RELOADPIECE', '0') != '1': return False
            pid = T_label_id(w) if '#' in w and not is_cut(w) else None
            # the reload's destination is the parent web: its live id ([cand+0x1c]) when the parent is a trace web
            isw = (lambda o: o.get('cid') == pid or o.get('cid') == wid) if pid is not None and os.environ.get('STEP2_RELOADCID', '1') == '1' \
                else (lambda o: bool(o.get('label')) and name_of(o['label']) == nm)
            for ptr in order:
                sts = sm.get(ptr, ())
                for st in sts:
                    if st['op'] != 0x163 or not any(o['kind'] == 1 and isw(o) for o in st['dst']): continue
                    # The use can be in a successor block. Component membership
                    # proves the reload defines this run without a same-block
                    # next-use guess.
                    if st['t'] in ts: return True
            return False
        out = []
        n = 0
        livec = collections.defaultdict(set)
        for (ptr, io), c in piece.items(): livec[find(c)].add(num[ptr])
        for c, ts in groups.items():
            R = {b for b, t, kd in refs if t in ts} - {65535}
            if not R: continue
            rr = [(b, t, kd) for b, t, kd in refs if t in ts]
            if all(kd == 'd' for b, t, kd in rr) and not (os.environ.get('STEP2_DEFSTORE', '1') == '1' and w.startswith('?') and
                                                          any(y[2] == 356 for b in R for y in tref.get(b, ()))):
                # Preserve the statement dependency even when a definition-only
                # piece never reaches the register worklist. Spilling its sole
                # definition can queue an unallocated source for a new split.
                if len(rr) == 1:
                    st = self._last_st(sm, stm0, order, rr[0][1])
                    if st is not None and st['op'] == 0x12 and len(st['dst']) == 1 and mine(st['dst'][0]):
                        self._dead_definitions.append(dict(parent=w, block=rr[0][0], statement=st,
                                                           kind=self.wflags.get(w, (0, 0))[1]))
                # a global's definition with its 0x164 store behind it is a piece (diplomacy_check pass 3: the global
                # stores ?DiploScratchFA3C#14e [7], #14d [8], #149 [14], #148 [16]; g1d r1. For every web:
                # pixel_to_tile 196 -> 192)
                self._dropped.append((w, R)); continue
            # An edge reload introduced by this cut defines the piece even
            # though it is absent from the pre-commit statement snapshot.
            if len(rr) < 2 and not any(kd == 'd' for b, t, kd in rr) and c not in edgec and not reloaded(ts):
                # A lone use goes to memory, unless the trace has that very piece at the next pass (diplomacy_check
                # pass 2: single-use constant pieces const 0x20cc#142 [137], const 2#154 [144], ...; why the
                # splitter keeps them is unread; g1d r1, STEP2_TWINKEEP=1: draw_map +9, diplomacy_check -30, off)
                tw_ = self._tw.get((name_of(w), frozenset(R), p + 1))
                ck = os.environ.get('STEP2_CONSTKEEP', '0')
                if ck != '0' and (w.startswith('const ') or (ck == 'all' and w.startswith('?'))):
                    pass   # a constant's (a global's) lone use: its reload is the piece's definition (g1e r1, measured)
                elif not (tw_ and os.environ.get('STEP2_TWINKEEP', '0') == '1' and self._twin_free(tw_)):
                    self._dropped.append((w, R)); continue
            n += 1
            lb = '%s@%d.%d' % (w, p, n)
            tr_ = {}
            for b in sorted(R):
                if set(byb.get(b, ())) <= set(ts):
                    tr_[b] = list(tref.get(b, ()))          # the piece has every reference of the block: its weights
                    if os.environ.get('STEP2_KINDFIT', '1') == '1':
                        # but only the kinds the current records still give it (with STEP2_RECKIND: diplomacy_check
                        # pass 2, _faction_history#30's `+=` in b29, use and definition at pass 1; the pass-3 piece
                        # #11 has the use only, prio 32; g1g r1)
                        nd = sum(1 for bb, t, kd in rr if bb == b and kd == 'd'); nu = sum(1 for bb, t, kd in rr if bb == b and kd != 'd')
                        rd = [y for y in tr_[b] if y[2] not in (355, 356) and y[1]]; ru = [y for y in tr_[b] if y[2] not in (355, 356) and not y[1]]
                        if len(rd) > nd or len(ru) > nu:
                            keep = set(map(id, rd[:nd] + ru[:nu]))
                            tr_[b] = [y for y in tr_[b] if y[2] in (355, 356) or id(y) in keep]
                else:
                    tr_[b] = [y for t in dict.fromkeys(t for bb, t, kd in rr if bb == b) for y in wt.get(t, ())]
            for b_, t_, kd_ in rr:
                if t_ in xtra:   # a clone / forwarded reference weighs as an ordinary one (diplomacy_check P3 b244: 2 + 2)
                    tr_.setdefault(b_, []).append((2, kd_ == 'd', xtra[t_], None))
            if os.environ.get('STEP2_RMWDEF', '1') == '1':
                self._rmw_def(tr_, rr, byb, sm, order, num, mine, hot=hot, stm0=stm0)
            Lb = (livec.get(c, set()) - R) - {65535}
            self._ptrefs[lb] = tr_
            self._made[lb] = dict(parent=w, R=R, L=Lb, tuples=set(ts))
            if c in edgec: self._edge.add(lb)
            # the edge reloads 0x10711a56 puts in for the piece (run_start 'edge' starts): into the predecessor's end
            # when it has one successor (that block then names the piece: '+' with weight 0 in the next table, and
            # counts in its N_b), else into a new edge block (battle_fight pass 3 b1100: const 0#17 and
            # _def_faction#5a reloads, N_b 2 -> 4; g1g r1)
            RL = set(); NE = 0; NEB = []
            for p_, k_, b_ in m['starts']:
                if k_ != 'edge' or (b_, 'in') not in piece or find(piece[(b_, 'in')]) != c: continue
                if len(succ_.get(p_, ())) == 1 and num.get(p_, 65535) != 65535: RL.add(num[p_])
                elif num.get(p_, 65535) == 65535 and os.environ.get('STEP2_EDGEPRED', '1') == '1':
                    # a predecessor that is an earlier edge block: the records give it no predecessors, so run_start
                    # never finds it delivering; the reload is no new edge block (battle_fight pass 2: 8 of
                    # _att_faction#3a's 13 predicted edge reloads, the trace has 2)
                    pass
                else: NE += 1; NEB.append((num.get(p_, 65535), num.get(b_, 65535)))
            self._made[lb]['RL'] = set(RL)
            out.append(dict(label=lb, parent=w, R=R, L=Lb, refs=rr, trefs=tr_, RL=RL, NE=NE, NEB=NEB,
                            reload_definition=c in edgec))
        # references gone to memory inside a piece's span stay the piece's (weight 0; the trace lists them in its R)
        inpc = set().union(*[pc['R'] | pc['L'] for pc in out]) if out else set()
        for b in sorted({b for b, t, kd in refs} - inpc - {65535}):
            for pc in out:
                span = pc['R'] | pc['L']
                if min(span) < b < max(span):
                    pc['Z'] = pc.get('Z', set()) | {b}; break
        for pc in out:
            tw = self._tw_get((name_of(w), frozenset(pc['R']), p + 1), pc, p)
            if tw and self._twin_free(tw):
                old = pc['label']; pc['label'] = tw; self._taken.add(tw)
                if (tw, p + 1) in self._reuse:   # STEP2_REUSECUT: the reused id's earlier web leaves no state behind
                    for d_ in (self.rem, self.xcls): d_.pop(tw, None)
                    self.reg.pop(tw, None)
                    rq = os.environ.get('STEP2_REUSEQ', '0')
                    if hasattr(self, '_cutq') and (rq == '1' or rq == '2' and not any(
                            tw in sv['webs'] for sv in self.serves[self.F.lab2i.get(tw, 0) + 1:])):
                        # its logged set is the new web's: the commits after this cut (STEP2_REUSE_REM's rule;
                        # pixel_to_tile const 0#22 kept the old web's {eax} from serve 12 and was starved at 25).
                        # =2 (default, ef2 r90): only when no trace commit after the label's serve lists it, so the
                        # old commit lists are all it has; suite 2615 kept, PREFIX 1445 -> 1470 (pixel_to_tile exact
                        # again). =1 (every renamed label): 2615 -> 2596 (dc 232 -> 222, es 467 -> 458). =0: off
                        self._cutq[tw] = max(self._cutq.get(tw, 0), p)
                self._ptrefs[tw] = self._ptrefs.pop(old); self._made[tw] = self._made.pop(old)
                if old in self._edge: self._edge.discard(old); self._edge.add(tw)
        return out

    def _rmw_def(self, tr_, rr, byb, sm, order, num, mine, hot=None, stm0=None):
        """the weight pass's definition cost of x in a two-address tuple x = x op y (0x1071483b: 0x10714c90 true and the
        destination operand's [+0x10] & 0xf set -> 0, else 2): 0x10714c90 (ops whose table entry has no 0x800 bit,
        L10714e25) is false when y is a memory operand (kind 2) or kind 5/6, so the definition weighs 2 once y's web
        is in memory and 0 while it is a register candidate (diplomacy_check b159, line 232: ?DiploScratchFA88 += 
        faction_force weighs 0 at passes 1-2 and 2 at pass 4 after _faction_force went to memory at pass 3; b161 with
        a register y keeps 0; g1g r1). The parent's weighting carries the old cost: re-cost it for the piece."""
        if hot is None:
            stt = {st['t']: st for ptr in order for st in sm.get(ptr, ())}
        else:
            stt = {}
            for b_, t_, k_ in rr:
                st_ = self._last_st(sm, stm0, order, t_)
                if st_ is not None: stt[t_] = st_
        mem = lambda o: o['kind'] in (2, 5, 6) or (o['kind'] == 1 and o['ck'] == 2 and o.get('label') and o['label'] in self.decided
                                                   and self.reg.get(o['label']) is None and not o['label'].startswith('const '))
        for b in list(tr_):
            ts = [t for t in byb.get(b, []) if t in {t_ for b_, t_, k_ in rr}]
            ys = tr_[b]
            ys_ = [y for y in ys if y[2] not in (355, 356)]
            if len(ys_) != len(ts) * 1 and len(ys_) < len(ts): continue
            out = []; k = 0
            for y in ys:
                if y[2] in (355, 356): out.append(y); continue
                # the def reference of t comes after its use references (sources are walked first)
                out.append(y)
            # pair each def reference (weight 0) with its tuple: the defs in walk order
            dts = [t for t in ts if t in stt and any(mine(o) for o in stt[t]['dst'])]
            di = 0
            for i, y in enumerate(out):
                if y[2] in (355, 356) or not y[1]: continue
                if di >= len(dts): break
                st = stt[dts[di]]; di += 1
                if y[0] != 0: continue
                src = st['src']
                if len(src) >= 2 and mine(src[0]) and any(mine(o) for o in st['dst']) and mem(src[1]):
                    out[i] = (2,) + tuple(y[1:])
            tr_[b] = out

    def _clones(self, p):
        """the statement-record tuples that are copies of a web's weighted definition (same op, same source labels, same
        destination label) in another block: 0x1074c92b's rematerialization clones -> {tuple: block number}"""
        stm, succ, order, T0, num = self.stm_at(p)
        if getattr(self, '_cl_p', None) == p: return self._cl
        defs = {}; where = {}
        for ptr in order:
            for st in stm[ptr]:
                where[st['t']] = ptr
        sig = lambda st: (st['op'], tuple(o.get('label') for o in st['dst']), tuple(o.get('label') or ('k%d' % o['kind']) for o in st['src']))
        for ptr in order:
            for st in stm[ptr]:
                if st['b9'] & 1 and st['op'] != 0x163 and st['dst'] and all(o.get('label') for o in st['dst']):
                    defs.setdefault(sig(st), []).append((ptr, st['t']))
        out = {}
        for k_, xs in defs.items():
            if len(xs) < 2: continue
            lb = k_[1][0]
            x = self.L.web(lb, p - 1)
            if not x: continue
            dts = {t for b, t, kd in x[1]['refs'] if kd == 'd'}
            if not any(t in dts for ptr, t in xs): continue
            for ptr, t in xs:
                if t not in dts: out[t] = num[ptr]
        if os.environ.get('STEP2_FORWARD', '1') == '1':
            # 0x10768e10 (the commit, a cut web with flag 4 clear, g1e r1): a web whose single definition is cheap to
            # redo is forwarded instead of split, its uses take the definition's source (0x10722dc2) and the web is
            # deleted (0x10711e52), so it leaves the batch (diplomacy_check pass 2: tmp9bb = op12(k5, _faction), its
            # b9 / b425 uses become _faction's). A weighted use tuple of a web no statement record names any more
            present = set()
            for ptr in order:
                for st in stm[ptr]:
                    for o in st['src'] + st['dst']:
                        if o.get('label'): present.add(o['label'])
            walked = {num[ptr] for ptr in order}
            if p >= 1:
                labs = set().union(*[set(P_) for P_ in self.L.passes[:p]])
                for lb in labs:
                    x_ = self.L.web(lb, p - 1)
                    if not x_: continue
                    d = x_[1]
                    if lb in present or is_cut(lb) or not any(kd == 'd' for b, t, kd in d['refs']): continue
                    # deleted, not merely unwalked: its definition's block is in the records without the definition
                    if not any(kd == 'd' and t not in where and b in walked for b, t, kd in d['refs']): continue
                    for b, t, kd in d['refs']:
                        if kd == 'u' and t in where and t not in out: out[t] = num[where[t]]
        self._cl_p = p; self._cl = out
        return out

    def _tw_get(self, key, pc, p):
        """the twin of a predicted piece. STEP2_TWALT (ef3 r93): when several trace pieces share the key (one block
        cut into two pieces at its second definition: NetSessionPickerWin::initialize pass 6, tmp26d#22 and tmp26d#45
        both [11]), take the free one whose references equal the piece's, else the first free one. A unique renamed
        run with complete reference identity outranks a block/name fallback with different references."""
        tw = self._tw.get(key)
        alt = self._twalt.get(key, ())
        refs = collections.Counter(pc['refs'])
        table = self.L.passes[p] if p < len(self.L.passes) else {}
        if len(alt) >= 2 and os.environ.get('STEP2_TWALT', '1') == '1':
            free = [lb for lb in alt if self._twin_free(lb)]
            if free:
                exact = [lb for lb in free if lb in table and collections.Counter(table[lb]['refs']) == refs]
                tw = exact[0] if len(exact) == 1 else tw if tw in free else free[0]
        if os.environ.get('STEP2_TWINTUPLES', '1') == '1':
            # A block/name twin can belong to another run in that block.
            # The splitter may give this run a different temporary symbol;
            # prefer its unique complete reference identity over that guess.
            d = table.get(tw)
            if not tw or not d or collections.Counter(d['refs']) != refs:
                exact = self._tw_tuples(pc, p)
                if exact: tw = exact
        return tw

    def _tw_tuples(self, pc, p):
        """a trace piece born at pass p + 1 with the predicted piece's reference tuples, under another name: the
        piece's node can name a temporary (draw_map pass 10: the pieces of _source_x#32 / _source_y#33 over b50 / b53
        are tmp212#14 / tmp17f#8; g1d r1). Require a unique multiset of (block, tuple, kind), not just tuple addresses."""
        L = self.L
        if p >= len(L.passes): return None
        refs = collections.Counter(pc['refs'])
        if not refs: return None
        matches = []
        for lb, d in L.passes[p].items():
            if is_cut(lb) or lb in self._made or lb not in self.F.lab2i: continue
            if name_of(lb) == name_of(pc['parent']) and os.environ.get('STEP2_TWINTUPLES', '1') != 'all': continue
            if p - 1 < len(L.passes) and p >= 1 and lb in L.passes[p - 1]: continue
            if collections.Counter(d['refs']) == refs: matches.append(lb)
        return matches[0] if len(matches) == 1 else None

    def _requeue(self, rest, flagged, p):
        """0x10717220's worklist order: flagged (revisited) pieces after the unvisited ones, the non-constants by weight
        (benefit, highest first), then the constants in the order they were put back"""
        if os.environ.get('STEP2_REQUEUE', '1') == '1':
            # read (g1d r1): a non-constant goes before the first flagged node whose weight is >= its own and before
            # any flagged constant: ascending weight, the later flagged first among equals; a constant is appended at
            # the end (draw_map pass 14: local6#d, local6#c, _current_pixel_y#2a (-2) before _draw_type#5a (0))
            ft = getattr(self, '_flt', {})
            nc = sorted([x for x in flagged if not x.startswith('const ')], key=lambda x: ((self.benefit(x, p) or 0), -ft.get(x, 0)))
            cs = sorted([x for x in flagged if x.startswith('const ')], key=lambda x: ft.get(x, 0))
            return list(rest) + nc + cs
        nc = sorted([x for x in flagged if not x.startswith('const ')], key=lambda x: -(self.benefit(x, p) or 0))
        return list(rest) + nc + [x for x in flagged if x.startswith('const ')]

    def _push(self, lb, p, ben):
        """0x1071715c (called by 0x1071700b when !(c+6 & 1)): weight + the load cost (0x10714c76 under /Ot: 1 for a
        constant, 2 otherwise) > 0 and a copy-preference partner (list [+0x34]) whose register [+0x1c] is still in
        the piece's set [+0x20], the strongest ([+8]) first: the set becomes that register and the weight 1. The
        partners are not traced; their registers come from the trace's own preferences of the label (the pushed
        serve's own note: draw_map const 0#19 ecx, diplomacy_check const 0#1c eax, const 0#147 ebx; g1d r1)
        -> the register or None"""
        fl = [f for q, f in self.pf.get(lb, ())]
        if fl and lb not in self._made and (fl[-1] >> 16) & 1: return None
        if lb in self._edge: return None
        if ben + (1 if lb.startswith('const ') else 2) <= 0: return None
        pref = collections.Counter()
        for j, s_ in enumerate(self.S):
            if s_['label'] == lb:
                for r, v in (s_.get('own') or {}).items(): pref[r] = max(pref[r], v)
        for r, v in (self.F.pref.get(lb) or {}).items(): pref[r] = max(pref[r], v)
        rem = set(self._rem(lb, p))
        if os.environ.get('STEP2_PUSHAV', '1') == '1':
            # the trace's own pushed serve of the label in this pass: its one register was in the set (the model's
            # Live-based set can have lost it: diplomacy_check pass 43, const 0#1c eax, const 0#147 ebx)
            for k, s_ in enumerate(self.S):
                if s_['label'] == lb and s_['npass'] == p and s_['reg'] and len(s_.get('avail') or ()) == 1: rem |= set(s_['avail'])
        c = [(v, r) for r, v in pref.items() if r in rem and v > 0]
        if not c: return None
        return max(c, key=lambda x: (x[0], -ORDER.index(x[1]) if x[1] in ORDER else 0))[1]

    def _revisit_marks(self, w, p):
        """the markers of a no-register revisit split (read, g1d r1): without +6 & 1, 0x1074ffbb puts a single-web
        marker at the top of every block of the web's range it is live into ([b+0x40]); with it, 0x10724dc7 finds the
        web's edge reloads (0x163, destination [op+0x11] & 0x80), deletes them and puts the marker at the top of each
        successor of their block that the web is live into. -> {('start', block number)}"""
        stm, succ, order, T0, num = self.stm_at(p)
        ev, lin, lout = self.web_live(w, p)
        fl = [f for q, f in self.pf.get(w, ()) if q <= p] or [f for q, f in self.pf.get(w, ())]
        f6 = ((fl[-1] >> 16) & 1) if fl and w not in self._made else (w in self._edge)
        if fl and w in self._made and os.environ.get('STEP2_TWFLAGS6', '1') == '1' and any(q <= p for q, f in self.pf.get(w, ())):
            # STEP2_TWFLAGS6 (ef4 r98): as STEP2_TWFLAGS in _splittable, a twin's [+6] & 1 is its traced pick's
            # (BasePop::calculate_dimensions pass 5: const 0#64, flags 0x16c02, gets the rV marker at b112 and the
            # trace's piece const 0#6c [112, 114])
            f6 = (fl[-1] >> 16) & 1
        wid = T_label_id(w) if '#' in w and not is_cut(w) else None
        # the operand's web id ([cand+0x1c]) is the live one; its label is the tracer's name for the node pointer
        mine = (lambda o: o.get('cid') == wid) if wid is not None and os.environ.get('STEP2_REVCID', '1') == '1' else \
               (lambda o: bool(o.get('label')) and name_of(o['label']) == name_of(w))
        rvfirst = os.environ.get('STEP2_RVFIRST', '1') == '1'
        if f6 and self.s2.get('edge') is not None and os.environ.get('STEP2_REVEDGE', '1') == '1' and not rvfirst:
            mk = self._edge_marks(w, p)
            if mk: return mk
        if f6 and os.environ.get('STEP2_RVMARK', '1') == '1' and self.s2.get('rv'):
            # STEP2_RVMARK (ef3 r93): the trace's own 0x10724dc7 marker sites (rV records) for this web at this pass:
            # the predecessor block of each deleted edge reload's block gets the marker (BasePop::exec pass 5: _x#e's
            # reloads in b100 / b101 put the marker at b102, so b102's use leaves the piece [91, 95, 96, 97] as traced;
            # the reloads predate the traced eR records, so _edge_marks found none)
            mk = set()
            for r in self.s2['rv']:
                if r['npass'] != p or not (r.get('label') == w or
                        (wid is not None and r['wid'] == wid and r.get('label') and name_of(r['label']) == name_of(w))):
                    continue
                if r['pnum'] != 65535:
                    mk.add(('start', r['pnum']))
                elif r['pred'] in stm:
                    # Several edge records share number 65535. The native
                    # revisit names the physical marker record, not a number.
                    mk.add(('pstart', r['pred']))
            if mk: return mk
        if rvfirst and f6 and self.s2.get('edge') is not None and os.environ.get('STEP2_REVEDGE', '1') == '1':
            # STEP2_RVFIRST (ef4 r98): the trace's own rV marker sites for this web and pass before the eR-derived
            # ones (BasePop::calculate_dimensions pass 6: const 0#79's rV markers at b67 / b74 / b75 give the trace's
            # [66], [73], [76..91]; the eR-derived set cut it [66, 73, 76], [77..91])
            mk = self._edge_marks(w, p)
            if mk: return mk
        if f6:
            mk = set()
            for ptr in order:
                for st in stm.get(ptr, ()):
                    # the operand labels of the edge blocks are often a reused pointer's older name: match the name,
                    # the web is the one live into the successor
                    if st['op'] == 0x163 and any(o['kind'] == 1 and o['fl'] & 0x8000 and mine(o) for o in st['dst']):
                        for q in succ.get(ptr, ()):
                            if q in lin: mk.add(('start', num[q]))
            if mk: return mk
            # no edge reload found (the edge blocks' operand labels are unreliable): the per-web path as before,
            # unless STEP2_REVCUT=all (every live-in block, as 0x1074ffbb)
            if os.environ.get('STEP2_REVCUT', '1') != 'all': return None
        return {('start', num[ptr]) for ptr in lin if ptr in num}

    def _span(self, lb, p):
        if lb in self._made and self._made[lb].get('R'): return set(self._made[lb]['R'])
        return self.L.blocks(lb, p - 1)

    def _edge_marks(self, w, p):
        """0x10724dc7 from the traced edge reloads (eR records, g1e r1): for each live edge reload whose destination
        is the web, a single-web marker at the top of each predecessor of the reload's block the web is live out of:
        the block whose exit the reload serves (the eR predecessor). A reload is live from its 0x10711a56 creation
        until a revisit deletes it; one made for another piece of the same variable belongs to the web when the web
        spans the predecessor and that piece no longer does (diplomacy_check 56/60, draw_map 3/3 revisits exact, with
        the trace's own spans). Reloads created after the stepped pass are the trace's (like its statement lists).
        -> {('start', block number)} or None"""
        if not hasattr(self, '_eev'):
            self._eev = sorted([('E', e['seq'], e) for e in self.s2['edge']] + [('R', r['seq'], r) for r in self.s2.get('rv', ())],
                               key=lambda x: x[1])
        i_end = next((i for i, s_ in enumerate(self.S) if s_['npass'] > p), len(self.S))
        live = {}
        for kind, sq, x in self._eev:
            if kind == 'E':
                if x['serve'] < i_end: live[x['t']] = x
            elif x['npass'] < p: live.pop(x['t'], None)
        sp = self._span(w, p); nm = name_of(w)
        out = set()
        for e in live.values():
            lb = e['label']
            if not lb or e['pnum'] == 65535: continue
            if lb == w:
                if not sp or e['pnum'] in sp: out.add(e['pnum'])
            elif name_of(lb) == nm and e['pnum'] in sp and e['pnum'] not in self._span(lb, p):
                out.add(e['pnum'])
        return {('start', b) for b in out} or None

    def _pwflags(self, w, p):
        """STEP2_PWFLAGS (ef4 r98): the per-web placer's flag byte, the web's [+6] (0x1072561a's argument; pwlog
        checks the traced calls with it): bit 2 makes a call keep the free set (no pm3). The model passed 0; the web's
        own flags come from its latest traced pick up to this pass, else from a traced placer call on the same label
        (veh_draw pass 17: tmp37c#74, [+6] = 2, keeps the def and the use at b124 in one piece, the trace's tmp37c#1;
        the model's two pm3 markers there left both in memory). 0 when the trace has no record of the label"""
        if os.environ.get('STEP2_PWFLAGS', '1') != '1': return 0
        fl = [f for q, f in self.pf.get(w, ()) if q <= p]
        if fl: return (fl[-1] >> 16) & 0xff
        if not hasattr(self, '_pwwfl'):
            self._pwwfl = {}
            for sv in self.s2.get('serves', ()):
                for pw in sv.get('pw') or ():
                    self._pwwfl.setdefault(pw['web'], pw['wfl'])
        f = self._pwwfl.get(w)
        return (f >> 16) & 0xff if f is not None else 0

    def _splittable(self, lb, p):
        """0x1071700b's split test: [+6] & 1 (the weight pass 0x1071431d sets it at a 0x163 reload whose destination
        has [op+0x11] & 0x80, which only the edge reloads of 0x10711a56 set), or the first and last blocks differ
        ([+0x28] != [+0x30], approximated as references in >= 2 blocks) and byte [+7] > 0 (one per source operand in a
        0x164 store tuple, and per flagged use passing 0x107142f8). A trace web: its own pick flags; a predicted piece:
        run_start's edge starts and its 0x164 references (g1d r1; draw_map's 10 flagged no-register revisits: 10/10,
        the blocks-only test 7/10)"""
        twf = os.environ.get('STEP2_TWFLAGS', '2')
        if twf != '0' and lb in self._made and any((q == p) if twf == '1' else (q <= p) for q, f in self.pf.get(lb, ())):
            # STEP2_TWFLAGS (ef4 r98): a twin piece (model cut, trace label) picked by the trace carries the trace's
            # own pick flags ([+6] & 1, [+7]) of its latest pick up to this pass, as a trace piece does; the nosplit
            # guess and the model's edge set do not apply (=1: only a pick in this very pass). control_turn pass 10:
            # tmpca4#3d (flags 0x2006c02, b77/b79/b88) is re-split as traced; pass 11: const 1#3c and const -1#3e~1
            # (flags 0x12c02, an edge reload) join the revisit batch
            fl = [f for q, f in self.pf[lb] if ((q == p) if twf == '1' else (q <= p))]
            x = self.L.web(lb, p - 1)
            bs = {b for b, t, kd in x[1]['refs']} - {65535} if x else set()
            return bool((fl[-1] >> 16) & 1 or (len(bs) >= 2 and (fl[-1] >> 24) & 0xff > 0))
        if lb in self.nosplit: return False
        x = self.L.web(lb, p - 1)
        bs = {b for b, t, kd in x[1]['refs']} - {65535} if x else set()
        if os.environ.get('STEP2_SPLITTEST', '1') == '0': return len(bs) >= 2
        fl = [f for q, f in self.pf.get(lb, ()) if q <= p] or [f for q, f in self.pf.get(lb, ())]
        if fl and lb not in self._made:
            f6 = (fl[-1] >> 16) & 1; f7 = (fl[-1] >> 24) & 0xff
        else:
            f6 = lb in self._edge
            f7 = sum(1 for xs in self.trefs(lb, p).values() for y in xs if y[2] == 356)
        return bool(f6 or (len(bs) >= 2 and f7 > 0))

    def force_cut(self, w, R, P, p):
        """a split delta: web w cut at the boundary of blocks R (a start marker on each block of R entered from outside, an end marker on each block of R left to outside) at the
        start of pass p; pieces inside R are memory when P is None. -> the pieces (or None when nothing is cut)"""
        if os.environ.get('STEP2_PIECEPW', '0') == '1': return self.force_cut_pw(w, R, P, p)
        if os.environ.get('STEP2_LRCUT', '0') == '1': return self.force_cut_lr(w, R, P, p)
        stm, succ, order, T0, num = self.stm_at(p)
        x = self.L.web(w, p - 1)
        if not x: return None
        if not ({b for b, t, kd in x[1]['refs']} & R): return None
        mk = set()
        for ptr in order:
            a = num[ptr]
            for q in succ.get(ptr, ()):
                b = num.get(q)
                if b is None or b == 65535 or a == 65535: continue
                if os.environ.get('STEP2_FORCEGAP', '0') == '1':
                    # em r35b (test): mark the gap's boundary instead of R's. A block of R entered both from R and
                    # from the gap keeps the piece from its R predecessors; the gap edge gets a reload.
                    if a in R and b not in R: mk.add(('start', b))
                    elif a not in R and b in R: mk.add(('end', a))
                elif a not in R and b in R: mk.add(('start', b))
                elif a in R and b not in R: mk.add(('end', a))
        self._force = {w: mk}
        try:
            pcs = self.cut2([], [], p, self._class(w), batch=[w])
        finally:
            self._force = {}
        if not pcs: return None
        self._recount([w], pcs, p)
        self._mk_pseudo(pcs, p - 1)
        for pc in pcs:
            self._new_piece(pc, p)
            if P is None and pc['R'] <= R:
                self._ben_new[pc['label']] = min(0, self._ben_new.get(pc['label'], 0))
            self.events.append((p, 'split', w, pc['label'], sorted(pc['R']), self.P.get((p, pc['label'])), self._ben_new.get(pc['label'])))
        return pcs

    def force_cut_pw(self, w, R, P, p):
        """STEP2_PIECEPW (sg r64; solve --piece-perweb): a marker-granular split delta. Web w is cut at the start of
        pass p as a starved web of a re-split with fewer than 3 starved webs: the per-web placer's markers (pm1 before
        a use with no register left, pm3 before a call that leaves none, pm2/pm4/pm5 at block ends), so a piece can
        end inside a block at a call (base_build tmp2704#504: the image's ecx piece is the first use of b1459, before
        its armor call). R only selects the piece target (piece_of); the cut itself is the placer's. Pieces inside R
        are memory when P is None. -> the pieces (or None when nothing is cut)"""
        x = self.L.web(w, p - 1)
        if not x: return None
        if not ({b for b, t, kd in x[1]['refs']} & R): return None
        saved = self._force; self._force = {}
        try:
            pcs = self.cut2([w], [], p, self._class(w), batch=[w])
        finally:
            self._force = saved
        if not pcs: return None
        self._recount([w], pcs, p)
        self._mk_pseudo(pcs, p - 1)
        for pc in pcs:
            self._new_piece(pc, p)
            if P is None and pc['R'] <= R:
                self._ben_new[pc['label']] = min(0, self._ben_new.get(pc['label'], 0))
            self.events.append((p, 'split', w, pc['label'], sorted(pc['R']), self.P.get((p, pc['label'])), self._ben_new.get(pc['label'])))
        return pcs

    def force_cut_lr(self, w, R, P, p):
        """STEP2_LRCUT (sk r166; solve --piece-live): a live-range split delta. R is the piece's LIVE block set, not
        its reference blocks: a block of R may hold no reference of w (a loop head the value only passes through).
        Web w is cut at the start of pass p on every flow edge that crosses R's boundary while w is live across it
        (both ends in w's live blocks): an edge marker ('edge', a, b) as the region partition places them, at the
        source's end when it has one successor, else in the pseudo edge block between them or at the target's
        start; the splitter then builds the pieces and the post-pass gives them their entry reloads and exit
        stores. An edge with a pseudo block (65535) between two real blocks is one edge. Edges inside R, and edges
        w is not live across, get no marker (force_cut marks every boundary block, whatever is live). Pieces inside
        R are memory when P is None. -> the pieces (or None when nothing is cut: R covers w's live range or misses
        it). The label must be a web in the worklist at pass p (dsplit applies only those)."""
        stm, succ, order, T0, num = self.stm_at(p)
        x = self.L.web(w, p - 1)
        if not x: return None
        live = self.L.blocks(w, p - 1)
        if not (live & R) or live <= R: return None
        # real-block flow edges, a pseudo (edge) block in between collapsed
        edges = set()
        for ptr in order:
            a = num.get(ptr)
            if a is None or a == 65535: continue
            for q in succ.get(ptr, ()):
                b = num.get(q)
                if b is None: continue
                if b != 65535: edges.add((a, b)); continue
                for q2 in succ.get(q, ()):
                    b2 = num.get(q2)
                    if b2 is not None and b2 != 65535: edges.add((a, b2))
        mk = set()
        for a, b in edges:
            if a not in live or b not in live or (a in R) == (b in R): continue
            mk.add(('edge', a, b))
        # no crossing edge: R is already a separate run of w (w dead on the edges between); the splitter's runs
        # (no markers) separate it
        self._force = {w: mk}
        try:
            pcs = self.cut2([], [], p, self._class(w), batch=[w])
        finally:
            self._force = {}
        if not pcs: return None
        self._recount([w], pcs, p)
        self._mk_pseudo(pcs, p - 1)
        for pc in pcs:
            self._new_piece(pc, p)
            if P is None and pc['R'] <= R:
                self._ben_new[pc['label']] = min(0, self._ben_new.get(pc['label'], 0))
            self.events.append((p, 'split', w, pc['label'], sorted(pc['R']), self.P.get((p, pc['label'])), self._ben_new.get(pc['label'])))
        self.events.append((p, 'lrcut', w, sorted(mk), [(pc['label'], sorted(pc['R']), sorted(pc.get('L', ()))) for pc in pcs]))
        return pcs

    # -- n_b after a cut (BACKEND 108.1): the cut webs leave the blocks they referenced, each new piece counts in the
    # blocks it references (memory references inside its span included)
    def _recount(self, cut, pieces, p):
        if not hasattr(self, 'nb_cur'):
            self.nb_cur = {}; self.f_cur = {}
            for q in sorted(self.F.passes):
                if q > p: break
                for b in self.F.passes[q]:
                    self.nb_cur[b['num']] = len(b['R']) + b['extra']; self.f_cur[b['num']] = b['f']
        for w in cut:
            x = self.L.web(w, p - 1)
            if not x: continue
            for b in {b for b, t, kd in x[1]['refs']}:
                if b in self.nb_cur: self.nb_cur[b] -= 1
        for pc in pieces:
            for b in pc['R'] | pc.get('Z', set()):
                if b in self.nb_cur: self.nb_cur[b] += 1
        if os.environ.get('STEP2_NBREC', '1') == '1':
            # N_b of the weight pass (0x10714465: the candidate webs referenced in the block, decided ones included, by
            # the 0x1071498b / 0x10714633 bit set, plus the weighed ones) is the number of distinct webs the block's
            # statements name: traced 2441 / 2445 diplomacy_check blocks against the re-split records of the same pass
            # (the rest are rematerialized clones). The recount from the weight tables kept webs whose references were
            # deleted (reloads, revisits) or decided since the last table: diplomacy_check b159 at pass 4 is 7, not 1
            # (?DiploScratchFA88#153's priority 78, not 26; g1g r1). Here: the records of this re-split, cut webs out,
            # the new pieces in
            stm, succ, order, T0, num = self.stm_at(p)
            cutl = set(cut); per = collections.defaultdict(set)
            for pc in pieces:
                # a constant's reference that no piece takes becomes an immediate (k7 in the next records: battle_fight
                # const 2#53's b657 / b658 uses after the pass-2 cut): no web there
                z = set() if pc['parent'].startswith('const ') else pc.get('Z', set())
                for b in pc['R'] | z: per[b].add(pc['label'])
                if os.environ.get('STEP2_RELOADS', '1') == '1':
                    for b in pc.get('RL', ()): per[b].add(pc['label'])
            if os.environ.get('STEP2_NBDROP', '1') == '1':
                # a group the model sends to memory is still a web that names its blocks: weighed, never inserted
                # (battle_fight pass 2: const 0#74 [1087], _target_x#57 [1086], _local_base#1 [217] ... 16 such pieces
                # in the pass-3 table, no 0x15922 insertion; b1087's N_b 4 counts const 0#74; g1g r1)
                for k_, (w_, R_) in enumerate(getattr(self, '_dropped', ())):
                    for b in R_: per[b].add(('drop', w_, k_))
            for ptr in order:
                b = num[ptr]
                if b == 65535: continue
                labs = {o['label'] for st in stm[ptr] if st['b9'] & 1 for o in st['src'] + st['dst']
                        if o['kind'] == 1 and o['ck'] == 2 and o.get('label')}
                self.nb_cur[b] = len((labs - cutl) | per.get(b, set()))

    def _edges_at(self, p):
        """[(P, N, N_E, f_E)] for the edge blocks of the latest traced weight table at or before pass p"""
        if not hasattr(self, '_edq'):
            self._edq = collections.defaultdict(list); byq = collections.defaultdict(list)
            for b in self.tr['blocks']: byq[int(b['npass'])].append(b)
            for q, bl in byq.items():
                for i, b in enumerate(bl):
                    if int(b['num']) != 65535: continue
                    P_ = next((int(bl[j]['num']) for j in range(i - 1, -1, -1) if int(bl[j]['num']) != 65535), None)
                    N_ = next((int(bl[j]['num']) for j in range(i + 1, len(bl)) if int(bl[j]['num']) != 65535), None)
                    self._edq[q].append((P_, N_, b['nb'], b['factor']))
        qs = [q for q in self._edq if q <= p]
        if os.environ.get('STEP2_EDGEUNION', '1') != '1':
            return self._edq[max(qs)] if qs else []
        # a table lists only the blocks some weighed web references or is live in: an edge block keeps the N_E of
        # the latest table that lists it (diplomacy_check 156->157: in the pass-2 and pass-4 tables, not pass 3's)
        ed = {}
        for q in sorted(qs):
            k_ = collections.Counter()
            for P_, N_, n_, f_ in self._edq[q]:
                k_[(P_, N_)] += 1; ed[(P_, N_, k_[(P_, N_)])] = (P_, N_, n_, f_)
        return list(ed.values())

    def _spill_new_pieces(self, pieces, p):
        """The low-benefit, one-use reload case of RTM's post-weight spill walk 0x10715308."""
        spilled = set()
        for pc in pieces:
            if not pc.get('reload_definition') or len(pc['refs']) != 1 or pc['refs'][0][2] != 'u':
                continue
            benefit = getattr(self, '_ben_new', {}).get(pc['label'])
            if benefit is not None and benefit <= 0:
                spilled.add(pc['label'])
                self.events.append((p, 'spill', pc['label'], benefit))
        return spilled

    @staticmethod
    def _spill_source_gate(destination, source):
        """RTM's operand +0xc and allocation-class tests (0x15610/0x1584a).

        Type words index the class table at 0x107a09b0 by their upper nibble.
        Negative and unobserved table entries are not supported classes.
        """
        reference = destination.get('reference')
        if reference == 0: return False
        types = destination.get('type_word'), source.get('type_word')
        if reference is None or None in types: return None
        classes = (None, 0, 0, 0, 1, 0, None, 0, None, None, None)
        indices = [word >> 12 for word in types]
        if any(index >= len(classes) or classes[index] is None for index in indices): return None
        return classes[indices[0]] == classes[indices[1]]

    def _spill_rebuild_candidates(self, pieces, p):
        """RTM 0x1588d: deletion of a sole definition dirties an unallocated source.

        Experimental subset: opcode 0x12 with one candidate destination, and
        sources represented by this cut's new pieces.
        Extended snapshots use the operand +0xc and allocation-class gates.
        Legacy locals and unknown kinds must not borrow the temporary approximation.
        No general dead-code or multi-destination spill rewrite is claimed here.
        """
        if os.environ.get('STEP2_SPILL_REBUILD', '0') != '1': return []
        pending = []
        for dead in getattr(self, '_dead_definitions', ()):
            st = dead['statement']
            destination = st['dst'][0]
            captured = 'reference' in destination
            if not captured and dead['kind'] != 3: continue
            for operand in st['src']:
                if operand.get('kind') != 1 or operand.get('ck') != 2 or not operand.get('label'):
                    continue
                if operand.get('reg') or self.reg.get(operand['label']): continue
                if captured and self._spill_source_gate(destination, operand) is not True: continue
                for pc in pieces:
                    if pc['parent'] != operand['label'] or not any(t == st['t'] for b, t, kd in pc['refs']):
                        continue
                    if pc['label'] not in pending:
                        pending.append(pc['label'])
                        self.events.append((p, 'spill-rebuild', pc['label'], dead['parent'], st['t']))
        return pending

    def _new_piece(self, pc, p):
        """Predict._new_piece with n_b from the recount"""
        if not hasattr(self, 'nb_cur'): return Predict._new_piece(self, pc, p)
        L = self.L
        k = p - 1
        while len(L.passes) <= k: L.passes.append(collections.OrderedDict()); L.orders.append({})
        if not (pc['label'] in self.F.lab2i or pc['label'] in L.passes[k]) or pc.get('own_live'):
            # a twin of a trace piece keeps the trace's statement-level liveness (the same piece)
            L.passes[k][pc['label']] = dict(refs=pc['refs'], live=pc['R'] | pc['L'],
                                            livein=(pc['R'] | pc['L']) - {min(pc['R'])}, thru=set(pc['L']))
        self.wflags[pc['label']] = self.wflags.get(pc['parent'], (0, 0))
        const = pc['parent'].startswith('const ')
        ben = 0; prio = 0
        first = min(pc['R'])
        xs0 = pc['trefs'].get(first, [])
        if not any(x[2] in (355, 356) or x[1] for x in xs0):
            ben -= 1 if const else 2
        for b in sorted(pc['R']):
            n, f = self.nb_cur.get(b, 1), self.f_cur.get(b, 1); w = 0
            for x in pc['trefs'].get(b, []):
                w0 = x[0]
                if const and x[2] == 1 and w0 == 0 and os.environ.get('STEP2_REWEIGH', '0') == '1':
                    # gt2 r109: a store of the constant weighs 0 only while its destination is a register candidate
                    # in the table; VC6 re-weighs it to +1 once the destination's pieces have left it (base_build
                    # corpus: 30 const stores flip 0 -> 1 exactly when their destination label drops out, e.g. t221-235
                    # p28 -> p31). The parent's table weight is stale for a later cut: base_build const 0#14f~1 cut at
                    # 281-283 in pass 95 weighs 3 (l_68/l_e4/l_e8 decided by pass 94) and takes eax as in the image;
                    # with the parent's weights it weighs 0 and goes to memory
                    if not hasattr(self, '_tdefs'):
                        self._tdefs = collections.defaultdict(set)
                        for bb in self.tr['blocks']:
                            for l_, rr in bb['refs'].items():
                                for y in rr:
                                    if y[1]: self._tdefs[y[3]].add(l_)
                    al = getattr(self, 'alive', set())
                    if not any(l_ in al for l_ in self._tdefs.get(x[3], ())): w0 = 1
                ben += w0 * f
                if x[2] not in (355, 356): w += w0
            prio += n * f * max(0, w)
        for b in pc['L']:
            if b in pc.get('RL', ()) and os.environ.get('STEP2_RELOADS', '1') == '1': continue   # '+' with weight 0
            prio -= self.nb_cur.get(b, 1) * self.f_cur.get(b, 1)
        if os.environ.get('STEP2_EDGEL', '1') == '1':
            # the edge blocks (65535, 0x10713cd3 / the edge reloads of 0x10711a56) the piece is live through are blocks
            # of the weight pass too: -N_E f_E each. An edge block of the latest weight table at or before this pass,
            # between numbered blocks P and N in the table's list order, is live through when P and N are both in the
            # piece's span (traced 867 / 928 diplomacy_check, 1910 / 2079 battle_fight pieces exact; battle_fight
            # _att_faction#3a at pass 3: -7 over six edge blocks, diplomacy_check ?DiploScratchFA88#153 at pass 4: -2;
            # g1g r1)
            span = pc['R'] | pc['L']
            if os.environ.get('STEP2_EDGEQ', '1') == '1':
                # the edge blocks before this cut (the table of the pass that ends here) and the ones its own edge
                # reloads make; a piece is '+' (weight 0) in the edge blocks it reloads in (battle_fight pass 3:
                # _att_faction#3a reloads at 1100->1101 and 1134->1135, live through five new ones of other pieces)
                own = set(pc.get('NEB', ()))
                eds = [(P_, N_, n_, f_) for P_, N_, n_, f_ in self._edges_at(p - 1)]
                eds += [(P_, N_, n_, self.f_cur.get(P_, 1)) for (P_, N_), n_ in getattr(self, '_cutedges', {}).items()]
                for P_, N_, n_, f_ in eds:
                    if P_ in span and N_ in span and (P_, N_) not in own: prio -= n_ * f_
            else:
                for P_, N_, n_, f_ in self._edges_at(p):
                    if P_ in span and N_ in span: prio -= n_ * f_
        if os.environ.get('STEP2_TWINW', '1') == '1' and not is_cut(pc['label']):
            # a twin of a trace piece: the trace's own weighting of it at this pass (draw_map current source, pass 8:
            # const 0#43 [89-91] weighs 2 in the trace, -1 from the parent's split weights; its last-register note on
            # local304#4f then moves that serve from edi to ebx as traced; g1d r1)
            bs = [b for b in self.F.passes.get(p, ()) if pc['label'] in b.get('ben', {})]
            if bs: ben = sum(b['ben'][pc['label']] for b in bs)
            js = [j for j, s_ in enumerate(self.S) if s_['label'] == pc['label'] and s_['npass'] == p and s_.get('prio') is not None]
            if js: prio = self.S[js[0]]['prio']
            elif bs and os.environ.get('STEP2_TWINP', '1') == '1' and (p, pc['label']) in self.F.base_prio:
                # no serve of it at this pass: the trace's own weight table at this pass (battle_fight pass 3:
                # _att_faction#3a [1099-1141] 25 in the table, served at pass 5; 36 from the parent's split; g1g r1)
                prio = self.F.base_prio[(p, pc['label'])]
        self.P[(p, pc['label'])] = prio; self._pq[pc['label']].append(p)
        self._ben_new = getattr(self, '_ben_new', {}); self._ben_new[pc['label']] = ben

    # -- edge blocks a predicted cut makes, as records of the later partitions (g1i r1)
    def _traced_edge(self):
        """the trace's own edge blocks: {(pred num, target num)} over every traced partition's records"""
        if not hasattr(self, '_tredge'):
            G = self._records(); out = set()
            for k, AT in G['at'].items():
                for r, a in AT.items():
                    for x in (a['preds'] or ()):
                        if G['num'].get(x) == 65535:
                            for y in (G['po'].get(x) or ()): out.add((G['num'].get(y), G['num'].get(r)))
                            if os.environ.get('STEP2_TREDGEK', '1') == '1':
                                # STEP2_TREDGEK (bf2): the edge record's predecessors as this partition lists them; G['po']
                                # keeps only the last partition's list, and a later cut can retarget an edge off the
                                # record (base_build 19492512, the pass-6 edge block on b700 -> b708 for _l_30#6c, is
                                # [b701, b700] up to pass 95 and [pass-96 edge block, b701] at 96). Without (700, 708)
                                # the model added its own pass-6 block on that edge in front of the traced one, b708
                                # joined b700's region at the pass-96 cut instead of b701's, and _l_64#79's b716 use
                                # went to memory (the trace's _l_64#2e3 is [701, 702, 706, 716]; serve 806)
                                for y in ((AT.get(x) or {}).get('preds') or ()): out.add((G['num'].get(y), G['num'].get(r)))
            self._tredge = out
        return self._tredge

    def _mk_pseudo(self, pieces, p):
        """the new edge blocks of the rebuild after pass p's cut (0x10711a56 per join B, walking B's predecessor list
        in order; a critical predecessor whose set of undelivered pieces is not empty gets a new edge block, put at the
        FRONT of B's list (traced: 29 of 29 battle_fight joins with edge blocks list them first), unless its set equals
        the set of the block made last for B in this call: then the edge is retargeted there (the block's own list
        grows at the front). The partition 0x107251e5 visits the new block just before B, and B joins the region of its
        first visited predecessor, so the newest edge block decides B's region (battle_fight b623, pass 60: the
        epoch-0 block on the b609 group edges puts the latch in the call region, and the bounds tests b595-b598 get end
        markers). Only edges the trace has no edge block on are added (STEP2_PSEUDO=0: none)."""
        if os.environ.get('STEP2_PSEUDO', '1') != '1': return
        G = self._records(); tre = self._traced_edge()
        sets = collections.defaultdict(set)
        for pc in pieces:
            for e in pc.get('NEB', ()):
                if e[0] != 65535 and e[1] != 65535 and e not in tre: sets[e].add(pc['label'])
        if not sets: return
        self._npseudo = getattr(self, '_npseudo', [])
        for N in sorted({e[1] for e in sets}):
            r = G['rec'].get(N)
            if r is None: continue
            last = None
            for x in self._plist(r, p):
                P_ = G['num'].get(x)
                S_ = frozenset(sets.get((P_, N), ()))
                if not S_: continue
                if last is not None and last['set'] == S_:
                    last['preds'].insert(0, x)
                else:
                    last = dict(id=('PS', p, N, P_), target=r, preds=[x], set=S_, made=p)
                    self._npseudo.append(last)
            self.events.append((p, 'pseudo', N, [(b['preds'], sorted(b['set'])) for b in self._npseudo if b['made'] == p and b['target'] == r]))

    def _plist(self, r, p):
        """record r's predecessor list at pass p: the traced list of the latest partition at or before it, with the
        predicted edge blocks made before p in front (newest first) and their retargeted predecessors removed"""
        G = self._records()
        ks = [k for k in G['at'] if k <= p - 1]
        AT = G['at'].get(max(ks), {}) if ks else {}
        base = AT[r]['preds'] if r in AT and AT[r]['preds'] is not None else G['po'].get(r, ())
        out = list(base)
        for b in getattr(self, '_npseudo', ()):
            if b['target'] != r or b['made'] >= p: continue
            out = [b['id']] + [x for x in out if x not in b['preds']]
        return out

    def regions(self, part, cls):
        nps = [b for b in getattr(self, '_npseudo', ()) if b['made'] < getattr(self, '_part', self._k) + 1]
        if not nps: return Predict.regions(self, part, cls)
        G = self._records(); p = getattr(self, '_part', self._k) + 1
        ks = [k for k in G['at'] if k <= p - 1]
        kk = max(ks) if ks else None
        AT = G['at'].get(kk, {}) if kk is not None else {}
        saved = []; added = []
        def setp(d, k, v):
            saved.append((d, k, d.get(k, KeyError))); d[k] = v
        pin = G['pseudo_at'].setdefault(kk, set()) if kk is not None else set()
        for r in {b['target'] for b in nps}:
            pl = self._plist(r, p)
            setp(G['po'], r, pl)
            if r in AT:
                a = dict(AT[r]); a['preds'] = pl; setp(AT, r, a)
        for b in nps:
            x = b['id']
            setp(G['num'], x, 65535); setp(G['po'], x, list(b['preds']))
            tn = G['num'].get(b['target'])
            h = set(self.held(tn))
            for y in b['preds']: h &= set(self.held(G['num'].get(y)))
            setp(G['held'], x, h)
            if b['target'] in AT:
                setp(AT, x, dict(pos=AT[b['target']]['pos'] - 0.5 + 0.001 * len(added), held=h, preds=list(b['preds'])))
            if x not in pin: pin.add(x); added.append(x)
        try:
            return Predict.regions(self, part, cls)
        finally:
            for d, k, v in reversed(saved):
                if v is KeyError: d.pop(k, None)
                else: d[k] = v
            for x in added: pin.discard(x)

    # -- the stepping (Predict.run's second half with both pass-end rules)
    def run(self, last_pass, verbose=False, start=None):
        """start = a trace serve index: step from there with no edit (the validation); otherwise Predict.run's own
        divergence"""
        if start is None:
            self._crossing = lambda: None
        else:
            self._crossing = lambda: start
            self.cross = True
        F, S, L = self.F, self.S, self.L
        self._step = True
        # flags set by the walks of the serves before the divergence
        return self._run(last_pass, start)

    def _run(self, last_pass, start):
        F, S, L = self.F, self.S, self.L
        # Predict.run up to the divergence (replay part), then our stepping: reuse its preparation by running it with
        # last_pass = 0 (it returns before stepping)
        Predict.run(self, 0)
        div = getattr(self, 'div', None)
        if div is None: return []
        for k in range(div):
            for g in self.visit.get(k, ()):
                if g['demand'] == g['regs']: self.flagged.add(g['t'])
        p = S[div]['npass']
        decided = self.decided; alive = self.alive
        work = self._worklist(div, p, decided)
        # webs the trace weighed but never served (cut before their turn) are alive too until a cut takes them
        # (a cut web's id is reused by a later piece of the same name: draw_map const 0#21, cut at the pass-5 re-split,
        # is the pass-7 piece over b52-91 again; only the passes up to its cut are the old web)
        cutq = {}
        for i, sv in enumerate(self.serves[:div]):
            if S[i]['split']:
                for w in sv['webs']:
                    if not sv['left'][w]: cutq[w] = max(cutq.get(w, 0), S[i]['npass'])
        for i, t in enumerate(self.flat[:div]):
            if S[i]['split']:
                for lb, _, _ in t.get('cuts', ()): cutq[lb] = max(cutq.get(lb, 0), S[i]['npass'])
        if os.environ.get('STEP2_BATCHCUT', '1') == '1':
            # every web of a traced re-split batch (sx/bt, s2['batches']) is cut there, the no-register revisit
            # batches (0x10724dc7 / 0x1074ffbb, no markers logged) included (diplomacy_check pass 38: 60 webs of
            # earlier passes, never served, stayed alive in the worklist; g1d r1)
            for k, labs in self.s2.get('batches', ()):
                if 0 <= k < div:
                    for lb in labs: cutq[lb] = max(cutq.get(lb, 0), S[k]['npass'])
        reuse = os.environ.get('STEP2_REUSE', '1') == '1'
        # a weighed web that never entered the worklist (no 0x15922 insertion in the trace: diplomacy_check's
        # ?DiploScratch* globals, sym603#82) is no candidate (s2['ins'], g1d addpf.py; STEP2_INS=0 restores)
        insd = self.s2.get('ins') if os.environ.get('STEP2_INS', '1') == '1' else None
        self._cutq = {lb: q for lb, q in cutq.items() if any(lb in L.passes[k] for k in range(q, min(p, len(L.passes))))}
        self._cutq0 = {lb for lb in cutq if lb not in self._cutq}
        for lb in self._cutq: self.rem.pop(lb, None)
        gone = set()
        if os.environ.get('STEP2_NEVERSRV', '1') == '1' and div > 0:
            # STEP2_NEVERSRV (bf2 r5): every candidate of the worklist is served (a register or memory) or cut by a
            # re-split before the function ends; a weighed web the trace never serves and never cuts was deleted (a
            # copy forwarded into its uses, STEP2_WALKFWD). At a start past its deletion it is no candidate:
            # gen_terrain_poly from pass 48, tmp1f72#1c5 / tmp1ed4#1be (copies of tmp1f66#1c4 / tmp1eba#1bc, served
            # in passes 1-2; the later records read those webs at the copies' uses) stayed alive and took ecx / edx
            # (a web cut and then inserted again, the id reused, counts from its last insertion: gen_terrain_poly
            # _corner#91, cut in the pass-10 batch, inserted at 11, never served or cut again)
            served_all = {sv['label'] for sv in S}
            cut_at = collections.defaultdict(int)
            for i, sv in enumerate(self.serves):
                if S[i]['split']:
                    for w_ in sv['webs']: cut_at[w_] = max(cut_at[w_], S[i]['npass'])
            for i, t in enumerate(self.flat):
                for lb_, _, _ in t.get('cuts', ()): cut_at[lb_] = max(cut_at[lb_], S[i]['npass'])
            for k_, labs in self.s2.get('batches', ()):
                for lb_ in labs: cut_at[lb_] = max(cut_at[lb_], S[k_]['npass'] if 0 <= k_ < len(S) else 0)
            def last_ins(lb_):
                q = (insd or {}).get(lb_) if insd is not None else None
                return max(q) if q else 0
            gone = {lb for k in range(min(p, len(L.passes))) for lb in L.passes[k]
                    if lb not in served_all and (lb not in cut_at or last_ins(lb) > cut_at[lb])}
        for k in range(min(p, len(L.passes))):
            for lb in L.passes[k]:
                if lb in F.lab2i or lb in decided or lb in alive or lb in gone: continue
                if lb in cutq and (not reuse or k + 1 <= cutq[lb]): continue
                # (and after its last traced cut: a reused id weighed again need not be a candidate again,
                # diplomacy_check ?DiploScratchFA60#a: inserted at 3, cut at 17, weighed at 39, never inserted again)
                if insd is not None and not any(cutq.get(lb, 0) < q <= p for q in insd.get(lb, ())): continue
                if self.prio(lb, p) is None: continue
                alive.add(lb); work.append(lb)
        out = []
        revisit = os.environ.get('STEP2_REVISIT', '1') == '1'
        if not hasattr(self, 'flag40'): self.flag40 = set(); self.nosplit = set(); self.pushed = set(); self._flt = {}
        if revisit and os.environ.get('STEP2_FLAGGED', '1') == '1' and self.s2.get('pflags'):
            # the trace's worklist at the divergence keeps the pieces a first no-register visit put back flagged
            # (0x1071700b: +5 |= 0x40, 0x10717220), across pass ends: a pick before it with no register, no split,
            # no 0x40 yet, that the trace picks again or cuts in a batch later and not before the divergence
            # (diplomacy_check pass 38: ?DiploScratchFA4C#140, flagged at an earlier pass, is the revisit that ends
            # it; the model had it decided; g1d r1)
            pfl = self.s2['pflags']; bats = self.s2.get('batches', ())
            for i in range(min(div, len(pfl))):
                lb = S[i]['label']
                if S[i]['reg'] is not None or S[i]['split'] or (pfl[i][1] >> 8) & 0x40 or lb in alive and lb not in decided: continue
                if any(S[j]['label'] == lb for j in range(i + 1, div)) or any(i <= k < div and lb in l for k, l in bats): continue
                if not (any(S[j]['label'] == lb for j in range(div, len(S))) or any(k >= div and lb in l for k, l in bats)): continue
                decided.discard(lb); self.flag40.add(lb); alive.add(lb); self._flt[lb] = i
                if lb not in work: work.append(lb)
            self.alive = alive
        if os.environ.get('STEP2_REINS', '1') == '1' and self.s2.get('ins'):
            # a label picked before the divergence and inserted into the worklist again after its last pick is a new
            # web under a reused id (diplomacy_check const 0#130: picked at passes 22 and 41, inserted at 42, the
            # first serve of pass 43; g1d r1)
            insd_ = self.s2['ins']; lastp = {}
            for i in range(div): lastp[S[i]['label']] = S[i]['npass']
            for lb, q0 in lastp.items():
                if lb in decided and any(q0 < q <= p for q in insd_.get(lb, ())):
                    decided.discard(lb); alive.add(lb); self.reg.pop(lb, None); self.rem.pop(lb, None)
                    self.flag40.discard(lb)
                    self._cutq[lb] = max(self._cutq.get(lb, 0), q0)   # its register set: the logs after the re-insertion
                    if lb not in work: work.append(lb)
            self.alive = alive
        dpend = []
        for lb, R, P in self.dsplit:
            if (os.environ.get('STEP2_LRCUT', '0') == '1' and lb not in work and lb in alive and lb not in decided):
                # STEP2_LRCUT (sk r167): a weighed web alive from the replay part but not in the stepping's worklist
                # (never served by the trace: enemy_move tmp4865#815, weighed at pass 30, cut at 74 / 88) is the web
                # the live-range cut takes; it enters the worklist with its pieces
                work.append(lb)
            if lb not in work or lb in decided:
                # STEP2_DSPLIT_LATE (bf2 r6): a split delta on a web born after the stepping starts (a later re-split's
                # piece: battle_fight tmp1a01#19~1, inserted at 42, const 0#85 at 46, the --piece targets of a pass-40
                # window) is applied when the web is in the worklist at a pass start; before, it was dropped and the
                # piece target read the uncut web
                if os.environ.get('STEP2_DSPLIT_LATE', '1') == '1' and lb not in decided: dpend.append((lb, R, P))
                continue
            pcs = self.force_cut(lb, set(R), P, p)
            if pcs is None: continue
            work = [w for w in work if w != lb] + [pc['label'] for pc in pcs]
            alive = (alive - {lb}) | {pc['label'] for pc in pcs}
            self.alive = alive
        while p <= last_pass:
            for d_ in list(dpend):
                lb, R, P = d_
                if lb in decided: dpend.remove(d_); continue
                if lb not in work: continue
                dpend.remove(d_)
                pcs = self.force_cut(lb, set(R), P, p)
                if pcs is None: continue
                work = [w for w in work if w != lb] + [pc['label'] for pc in pcs]
                alive = (alive - {lb}) | {pc['label'] for pc in pcs}
                self.alive = alive
                self.events.append((p, 'dsplit_late', lb, [pc['label'] for pc in pcs]))
            self._curp = p
            order = sorted(work, key=lambda lb: (-(self.prio(lb, p) if self.prio(lb, p) is not None else -10 ** 6),
                                                 -self._key(lb)) + self._tieid(lb))
            pending = [w for w in getattr(self, '_spill_pending', ()) if w in work and w not in decided]
            self._spill_pending = []
            trig = (pending[0], [], [], pending) if pending else None
            if revisit:
                order = self._requeue([lb for lb in order if lb not in self.flag40], [lb for lb in order if lb in self.flag40], p)
            k_ = len(order) if pending else 0
            while k_ < len(order):
                lb = order[k_]; k_ += 1
                self._cur_lb = lb
                if lb in self._fwd: continue
                ben = self.benefit(lb, p)
                zfree = False
                # STEP2_ZGLOBAL (bf2): a global under STEP2_ZSINGLE's gate (one block, more than 2 references) is served
                # like a local (order_veh serve 559, pass 48: ?OrderVehTutorialNoticeCounter@@3HA#7f, weight 0, b436,
                # `++counter` at L397 = load, add, store, eax in the trace; the model gave it memory and left the trace)
                zglob = os.environ.get('STEP2_ZGLOBAL', '1') == '1' and os.environ.get('STEP2_ZSINGLE', '1') == '1'
                if ben == 0 and os.environ.get('STEP2_ZFREE', '1') == '1' and (zglob or not lb.startswith('?')) and not lb.startswith('const '):
                    # weight 0 with a free two-address definition (0x10714c90: reload, use, def 0, store, use) still gets
                    # a register for a local/temporary (traced: diplomacy_check tmp114e#159, _base_id#61, tmp1249#15,
                    # battle_fight _att_strength#72, _withdraw#39e; 0 of the 15 weight <= 0 serves with a store and
                    # no register match: globals, or a definition that costs 2). A fit, the gate itself is unread; g1g r1
                    tr0 = self._ptrefs.get(lb) or self.trefs(lb, p)
                    zfree = any(x[1] and x[0] == 0 and x[2] not in (355, 356) for xs in tr0.values() for x in xs)
                    if zfree and os.environ.get('STEP2_ZSINGLE', '1') == '1':
                        # STEP2_ZSINGLE (ef3 r93): the serve gate's weight-0 exception (0x10720935, BACKEND 100.27):
                        # one block ([c+0x28] == [c+0x30]) and more than 2 references. Traced over the 30-function
                        # suite: 111 weight-0 non-constant pieces with a free definition get a register, all one
                        # block with refs > 2; the 55 multi-block ones never do (Console::on_key_click tmp201e#5f
                        # [399..403], BasePop::exec _x#e)
                        bs_ = {b for b, xs in tr0.items() if b != 65535 and any(x[2] not in (355, 356) for x in xs)}
                        nref = sum(1 for xs in tr0.values() for x in xs if x[2] not in (355, 356))
                        zfree = len(bs_) == 1 and nref > 2
                    elif zfree and lb.startswith('?'):
                        zfree = False   # STEP2_ZGLOBAL: a global needs the one-block gate
                bym = self._bytepath(lb, p)
                jd = F.lab2i.get(lb)
                dfm = os.environ.get('STEP2_DEFERMODEL', '1') == '1'
                if ben > 0 and jd is not None and S[jd]['label'] == lb and \
                        (self._defer(lb, p) if dfm else S[jd].get('out') == 'deferred') and \
                        os.environ.get('STEP2_DEFER', '1') == '1':
                    # STEP2_DEFER (ef3 r93): 0x1072096b, before the register choice: a piece without flag 0x400 (+4)
                    # goes through 0x107683e3, which can delete the candidate (0x10711e52) and return nonzero; the
                    # serve then moves on (0x10720888) with no register and no no-register path. Taken from the
                    # trace's own outcome ('chkr' hook): 10 suite serves, 8 of them flags 0x2002 (NetSessionPickerWin::
                    # initialize tmp26d#22 / tmp277#49, ReportIF::on_status tmpbdd#19 / tmpb8b#35); what 0x1076835b
                    # tests is unread. STEP2_DEFERDEL: the deleted candidate leaves the live set, so a later range walk
                    # does not meet it (ReportIF::on_status serve 137: the model's walk at sym116e#15f starved the
                    # deferred tmpb8b#35 and ended pass 22; the trace goes on)
                    out.append(dict(npass=p, label=lb, reg=None, split=False, prio=self.prio(lb, p), benefit=ben))
                    decided.add(lb)
                    if os.environ.get('STEP2_DEFERDEL', '1') == '1':
                        alive = alive - {lb}; self.alive = alive
                    continue
                av = self._avail(lb, p) if ben > 0 or zfree else []
                if not av and revisit and lb not in self.pushed and os.environ.get('STEP2_PUSH', '1') == '1':
                    r_ = self._push(lb, p, ben)
                    if r_:
                        # 0x1071715c: weight 1, the one register, back at the worklist head: served again at once
                        self.pushed.add(lb)
                        out.append(dict(npass=p, label=lb, reg=None, split=False, prio=self.prio(lb, p), benefit=ben))
                        self.events.append((p, 'push', lb, r_))
                        av = [r_]; ben = 1
                if not av and revisit:
                    # 0x1071700b, the no-register path: a first visit goes back into the worklist flagged (+5 |= 0x40),
                    # after the unvisited pieces (0x10717220); a flagged piece's visit re-splits it when it can be split,
                    # with every later flagged piece of the same kind (constant or not) that can be, else it is memory
                    if lb not in self.flag40 and k_ < len(order):
                        self.flag40.add(lb); self._flt[lb] = len(S) + len(self._flt)
                        order = order[:k_] + self._requeue([x for x in order[k_:] if x not in self.flag40],
                                                           [x for x in order[k_:] if x in self.flag40] + [lb], p)
                        out.append(dict(npass=p, label=lb, reg=None, split=False, prio=self.prio(lb, p), benefit=ben))
                        continue
                    if self._splittable(lb, p):
                        cst = lb.startswith('const ')
                        wle0 = (lambda x: (self.benefit(x, p) or 0) <= 0) if os.environ.get('STEP2_REVW', '1') == '1' else (lambda x: True)
                        batch = list(dict.fromkeys([lb] + [x for x in order[k_:] if x in self.flag40 and x.startswith('const ') == cst and wle0(x) and self._splittable(x, p)]))
                        o = dict(npass=p, label=lb, reg=None, split=True, prio=self.prio(lb, p), benefit=ben,
                                 starved=list(batch), walk=[], batch=batch, revisit=True)
                        out.append(o); decided.add(lb)
                        self.events.append((p, 'revisit', lb, batch))
                        trig = (lb, batch, [], batch); break
                if not av:
                    out.append(dict(npass=p, label=lb, reg=None, split=False, prio=self.prio(lb, p), benefit=ben))
                    decided.add(lb); continue
                j = F.lab2i.get(lb)
                # a piece the trace served: its commit's own neighbour list (the webs it took the register from) for
                # the trace's webs; Live only for the predicted ones
                # the trace's conflict edges, both directions (a commit lists only the neighbours still undecided, so
                # a reordered pair is found through the other piece's commit)
                known = j is not None
                inter = lambda w: ((lb, w) in self.tconf) if (known and not is_cut(w) and w in self.tlabels and not self._unseen(lb, w)) else L.interferes(lb, w, p - 1)
                nb = [w for w in alive if w != lb and (w not in decided or self.reg.get(w) is None) and inter(w)]
                r = self._pick(lb, av, nb, p)
                if os.environ.get('STEP2_REMFIRST', '1') == '1':
                    # the neighbours' sets before this serve is decided (else _rem, first called below, already takes
                    # r out of a web whose set is computed from the commits and the starve is missed; g1d r1)
                    for w in nb: self._rem(w, p)
                self.reg[lb] = r; decided.add(lb)
                if r and os.environ.get('STEP2_WALKFWD', '1') == '1':
                    # STEP2_WALKFWD (ef5 r100): the end of the colouring range walk (0x1071669f) hands the copies it
                    # collected to 0x10768492, which runs 0x1076835b on each (x = the walked piece's symbol counts as
                    # holding a register) and, when every source holds one (out == 1) and the cost is nonzero, forwards
                    # the copy's definition into its uses (0x10722dc2) and deletes the candidate (0x10711e52): it is
                    # never served (setup_player serve 50: tmpdf8#13c gets ebx; tmp1845#167 = [tmpdf8 + k], op 0x12,
                    # one definition and four uses in b93, is forwarded: the later records use tmpdf8#13c there and
                    # the trace never serves tmp1845#167; the model served it at 71). What the walk collects is
                    # approximated as the undecided copies whose definition has the walked piece as a source,
                    # excluding observed flag 0x400 at the collection gate (0x10716019). The other collection gates
                    # and cost remain approximate, as in STEP2_DEFERMODEL (one source web).
                    for c in self._walk_fwd(lb, p):
                        decided.add(c); self._fwd.add(c); alive = alive - {c}; self.alive = alive
                        self.events.append((p, 'fwd', c, lb))
                jl = F.lab2i.get(lb)
                if jl is not None and r and r == S[jl]['reg'] and os.environ.get('STEP2_REMLIVE', '1') == '1':
                    # Predict._rem gives a later trace piece back a register an earlier trace serve holds while the
                    # model has not decided it; once it is decided with that register, take it out again (it is no
                    # neighbour by the trace's commit lists, so the starve loop does not; diplomacy_check
                    # _regions#75 kept tmpb3f#cd's ecx; g1d r1)
                    for w, x in self.rem.items():
                        jw = F.lab2i.get(w)
                        # a later trace serve with r that conflicts with w by the trace's own edges takes r out of w in
                        # its own turn (diplomacy_check tmp11c6#11b kept eax through serve 73, its preference note moving
                        # tmpf24#15f to edx; g1g r1)
                        if jw is not None and jw > jl and os.environ.get('STEP2_REMCUT', '1') == '1' and any(
                                jl <= k_ < jw for k_ in self._cutk.get(w, ())):
                            # STEP2_REMCUT (ef2 r90): the trace cuts w at or after this serve and before serve jw, so
                            # jw serves a later web that reuses w's id, not w (order_veh pass 2: _veh_id#37 is cut by
                            # the serve-81 split, the label's serve 660 at pass 49 (esi) is another _veh_id piece; its
                            # avail {esi} took ebx out of #37's set and #37 left the starved list the trace's partition
                            # has it in)
                            continue
                        if not (jw is not None and jw > jl and S[jw]['reg'] and r in x and r not in S[jw]['avail'] and w not in decided):
                            continue
                        later = os.environ.get('STEP2_REMLIVE_LATER', '1') == '1' and any(
                            S[k]['reg'] == r and ((S[k]['label'], w) in self.tconf or (w, S[k]['label']) in self.tconf)
                            for k in range(jl + 1, jw))
                        if not later and L.interferes(w, lb, p - 1):
                            x.discard(r)
                starved = []
                for w in nb:
                    x = self._rem(w, p)
                    had = r in x; x.discard(r)
                    if had and not x: starved.append(w)
                hits = self.walk_hits(lb, p, j)
                walk = []
                # the set passed to 0x10724e7c: the starved webs when the region partition takes them (diplomacy_check
                # pass 1: 31/31 traced members, the 27 starved webs left out); none on the per-web path (pixel_to_tile)
                for t, blk in hits:
                    ws = self.carried(t, p, lb, blk)
                    if ws: walk.append((t, ws, self.locate(t, blk)))
                if bym and not hasattr(self, '_stm'): self.stm_at(p)   # (ef3: a byte marker before any walk, prune_protos)
                for t, ws in bym:   # a byte marker joins the split marker after the same tuple, else is one more
                    k2 = next((k for k, x in enumerate(walk) if x[0] == t), None)
                    if k2 is not None: walk[k2] = (t, list(dict.fromkeys(walk[k2][1] + ws)), walk[k2][2])
                    else: walk.append((t, ws, self.locate(t)))
                walk, batch = self.postpass(lb, p, walk)
                o = dict(npass=p, label=lb, reg=r, split=bool(starved or walk), prio=self.prio(lb, p), benefit=ben,
                         starved=starved, walk=walk, avail=av, batch=batch)
                out.append(o)
                if starved or walk:
                    trig = (lb, starved, walk, batch); break
            if not trig:
                break
            cut = set(trig[1]) | set(trig[3])
            carried_over = [lb for lb in order if lb not in decided and lb not in cut]
            if os.environ.get('STEP2_DEDUPWORK', '1') == '1':
                # a first no-register visit is requeued flagged while its served place stays in `order`: carried over
                # twice it was visited twice at the next pass (pixel_to_tile pass 8: _tile_x#29 first-visited again
                # at its pass-7 priority, then revisited; the trace revisits it once, at -10). The worklist holds a
                # piece once (ef r87)
                carried_over = list(dict.fromkeys(carried_over))
            self._part = p - 1
            rev = not pending and bool(out and out[-1].get('revisit')) and os.environ.get('STEP2_REVCUT', '1') == '1'
            if rev:
                self._force = {w: mk for w, mk in ((w, self._revisit_marks(w, p)) for w in trig[3]) if mk is not None}
            try:
                pieces = self.cut2(trig[1], trig[2], p, self._class(trig[0]), batch=trig[3])
            finally:
                if rev: self._force = {}
            self._recount(cut, pieces, p)
            for pc in pieces:   # a reused label is a new piece: unvisited, undecided
                if pc['label'] in cut:
                    decided.discard(pc['label']); self.flag40.discard(pc['label']); self.nosplit.discard(pc['label'])
                    self.pushed.discard(pc['label']); self.reg.pop(pc['label'], None); self.rem.pop(pc['label'], None)
            if not pending and out and out[-1].get('revisit'):
                # a revisit cut that gives a piece its parent's references back has not split it: memory next time
                for pc in pieces:
                    x = self.L.web(pc['parent'], p - 1)
                    if x and {b for b, t, kd in x[1]['refs']} - {65535} == set(pc['R']): self.nosplit.add(pc['label'])
            # the new edge blocks this cut's edge reloads make (one per edge; N_E = the pieces reloading there)
            self._cutedges = collections.Counter(e for pc in pieces for e in pc.get('NEB', ()))
            self._mk_pseudo(pieces, p)
            for pc in pieces:
                self._new_piece(pc, p + 1)
                self.events.append((p, 'prio', pc['label'], self.P.get((p + 1, pc['label'])), self._ben_new.get(pc['label']),
                                    [(b, self.nb_cur.get(b), self.f_cur.get(b), sum(x[0] for x in pc['trefs'].get(b, []))) for b in sorted(pc['R'])], sorted(pc['L']), sorted(pc.get('Z', ()))))
            spilled = self._spill_new_pieces(pieces, p + 1)
            self._spill_pending = self._spill_rebuild_candidates(pieces, p + 1)
            # a piece with one weight-pass reference (loads 0x163 and stores 0x164 aside) never enters the worklist (no
            # 0x15922 insertion: diplomacy_check 170 of 174 such trace pieces, battle_fight 277 of 293; with two or
            # more 416 of 420 and 986 of 988 do; ?DiploScratchFA98#14e, a global's definition and its store, was
            # served at pass 11; g1g r1)
            loneq = os.environ.get('STEP2_LONEQ', '1') == '1'
            # nor does a one-block local piece whose references are a definition and one op 0x2f / 0x33 use, no load or
            # store (the rematerialized copies: diplomacy_check tmpb50#24 [292], tmp9ed#2c, tmp9ed#29, tmpa0f#3d,
            # battle_fight tmp1b1e#1f0, #1a4: 6 of 6; tmpb55#2a, use op 0x12, and the 9 op-0x12 definitions with an
            # op 1 use are inserted). The model's definition must be the clone itself (no weight-pass tuple): its
            # trefs carry no 0x164 store, and battle_fight _stack_id#344 (definition, store, op 0x2f use) is inserted
            def lone_(pc):
                xs = [x for b, ys in pc['trefs'].items() for x in ys]
                # STEP2_LONECLONE (bf2): whether the definition is the cut's clone (no weight-pass line) is read from
                # the model's own references; the trace's weighting that LONETW substitutes gives the clone its line
                # (base_build tmp2bf8#24a [1124]: (2, True, 1, None) in the model, line 1784 in the trace's pass-3
                # table, so LONEMOV never saw a clone and the piece was inserted)
                clone0 = os.environ.get('STEP2_LONECLONE', '1') == '1' and any(x[1] and x[3] is None for x in xs)
                if os.environ.get('STEP2_LONETW', '1') == '1' and p < len(self.L.passes):
                    # STEP2_LONETW (px r15): a piece that is the trace's own (same label, same reference tuples at this
                    # pass) is judged on the trace's weighting: the model's records can carry a reused tuple address
                    # (base_build pass 13, tmp2ff4#fc [2111]: its definition 13635344 is an op 0x12 in the trace's
                    # table, a 0x164 store in the records the model cut with, so the piece looked lone and never
                    # entered the worklist; the trace inserts it at 14 and serves it at 67)
                    d_ = self.L.passes[p].get(pc['label'])
                    if d_ and {t for b, t, kd in d_['refs']} == {t for b, t, kd in pc['refs']}:
                        xs = [x for b, ys in Predict.trefs(self, pc['label'], p + 1).items() for x in ys]
                if sum(1 for x in xs if x[2] not in (355, 356)) == 1:
                    return not (pc.get('reload_definition') and self._ben_new.get(pc['label'], 0) > 0)
                ds = [x for x in xs if x[1]]
                return os.environ.get('STEP2_LONEMOV', '1') == '1' and not pc['label'].startswith('?') and len(pc['trefs']) == 1 \
                    and len(xs) == 2 and len(ds) == 1 and ds[0][0] != 0 and (ds[0][3] is None or clone0) and all(x[2] not in (355, 356) for x in xs) and \
                    all(x[2] in (0x2f, 0x33) or (x[2] == 1 and ds[0][2] == 1 and os.environ.get('STEP2_LONEMOV1', '1') == '1')
                        for x in xs if not x[1])
                # STEP2_LONEMOV1 (bf2): a rematerialized op-1 copy whose one use is an op-1 copy is not inserted either
                # (base_build pass 2: tmp2bf8#2a3's cut pieces #24e / #23b (op 0x2f use) and #24a [1124] (op 1 use)
                # are never inserted, #254 with the original definition is; the model served #24a at serve 89, pass 7.
                # The op-0x12 definitions with an op-1 use stay inserted)
            def fold_(pc):
                # STEP2_LOADFOLD (ef5 r100): a one-block local piece that is a load (op 1 from a memory operand, kind 6,
                # on a register-candidate base) whose one use is the very next tuple, an op 0x2f / 0x33 with no memory
                # operand of its own, never enters the worklist: the load folds into the use (suite fid7, two-reference
                # load pieces of this shape: 29 of 32 not inserted; diplomacy_check pass 19: tmpa0d#1b [463], the
                # model served it ahead of the trace's tmp9c2#156). The fold itself (where the load goes) is unread
                if os.environ.get('STEP2_LOADFOLD', '1') != '1' or pc['label'].startswith('?') or pc['label'].startswith('const '):
                    return False
                rr = pc['refs']
                if len(rr) != 2 or len({b for b, t, kd in rr}) != 1 or sorted(kd for b, t, kd in rr) != ['d', 'u']: return False
                td = next(t for b, t, kd in rr if kd == 'd'); tu = next(t for b, t, kd in rr if kd != 'd')
                stm_ = self._stm[0]
                for ptr, sts in stm_.items():
                    ix = {st['t']: k for k, st in enumerate(sts)}
                    if td not in ix or tu not in ix: continue
                    i_, j_ = ix[td], ix[tu]
                    if j_ <= i_ or any(x['b9'] & 1 for x in sts[i_ + 1:j_]): return False
                    d_, u_ = sts[i_], sts[j_]
                    if d_['op'] != 1 or u_['op'] not in (0x2f, 0x33): return False
                    if not any(o['kind'] == 6 for o in d_['src']): return False
                    if not any(o['kind'] == 1 and o.get('ck') == 2 for o in d_['src']): return False
                    if any(o['kind'] == 6 for o in u_['src']): return False
                    if os.environ.get('STEP2_FOLDLAST', '1') == '1':
                        # STEP2_FOLDLAST (px r16): over the fid7 suite's 20 pieces of this shape the 16 folded ones all
                        # have the last-use flag on the use's source (fl 0x8000 / 0x1000); base_build tmp3d69#43c and
                        # diplomacy_check tmp9cc#66 (fl 0x10) are inserted. A word load (width 4) into an op 0x33 with
                        # a dword destination is inserted too (base_build _l_48b#95 / #106, served at pass 95; one
                        # case, control_turn's word loads into op 0x2f fold)
                        us = [o for o in u_['src'] if o['kind'] == 1 and o.get('label') == pc['label'] or
                              (o['kind'] == 1 and o.get('ck') == 2 and o.get('cid') is not None and
                               any(o.get('cid') == x.get('cid') for x in d_['dst']))]
                        if us and not any(o['fl'] & 0x9000 for o in us): return False
                        if u_['op'] == 0x33 and any(x['kind'] == 1 and x['width'] == 4 for x in d_['dst']) and \
                                any(x['kind'] == 1 and x.get('ck') == 1 and x['width'] == 3 for x in u_['dst']):
                            return False
                    return True
                return False
            work = carried_over + [pc['label'] for pc in pieces if pc['label'] not in spilled and
                                   not (loneq and lone_(pc)) and not fold_(pc)]
            self._insb = getattr(self, '_insb', 0) + 1
            for k_, pc in enumerate(pieces):
                self._ins[pc['label']] = (p + 1 if os.environ.get('STEP2_TIEINS', '1') == '1' else self._insb, k_)
            # STEP2_DEFONLY (ef5 r100): a piece whose every reference is a definition (a global's definition and its
            # store, a dead definition) is no live candidate: over the 30-function suite (fid7) the 770 such trace
            # pieces are never served and never in a commit's neighbour list (lone use pieces are, 1,392 times), so no
            # serve starves it (diplomacy_check pass 17: const 0#ac edx starved ?DiploScratchF7F0#70 / #72 / #73 and
            # ?DiploScratchFA3C#149, def-only pieces of the pass-3 / pass-7 cuts, and ended the pass)
            dfo = os.environ.get('STEP2_DEFONLY', '1') == '1'
            alive = (alive - cut) | {pc['label'] for pc in pieces if pc['label'] not in spilled and
                                   not (dfo and pc['refs'] and all(kd == 'd' for b, t, kd in pc['refs']))}
            self.alive = alive
            p += 1
        return out


# ------------------------------------------------------------------ the inverse over step 2
class Replay2:
    """deltasearch's replay contract (reg {trace index: register}, order [trace index]) on the step-2 stepping: the
    trace's own serves before the earliest pass a delta touches, then Step2 from the first serve of that pass. A trace
    piece the stepping does not make again (re-cut differently) has no register (None)."""

    def __init__(self, tr, s2):
        self.tr, self.s2 = tr, s2
        self.S = tr['served']
        self.first = {}
        for i, s_ in enumerate(self.S): self.first.setdefault(s_['npass'], i)
        self.cache = {}
        self.F = passmodel.PFn(tr)
        self._bo = {}
        # pass window (solve --passes / --lines): step only passes lo..hi; the serves before lo and after hi keep the
        # trace's registers and order. A delta on a piece born before lo is replayed from lo (an approximation: the
        # passes before lo, where a raised piece could have been served earlier, are not re-stepped).
        self.win = None
        # piece targets (solve --piece, bf2 r105): [(web label, blocks R, register or None, worklist P)]. Every replay
        # cuts each web at R in pass P (a split delta every state carries) and reports the register of the stepped
        # piece that covers R as the synthetic target index len(S) + k. last[key]: the stepped pieces of that replay
        # (label, reg, prio, npass, blocks), read by the piece moves.
        self.pieces = []
        self.last = {}

    def base_split(self):
        return [(lb, tuple(sorted(R)), P) for lb, R, r, P in self.pieces if P is not None]

    def piece_blocks(self, M, o):
        lb = o['label']
        if lb in M._made: return set(M._made[lb]['R'])
        x = M.L.web(lb, o['npass'] - 1)
        return {b for b, t, kd in x[1]['refs']} if x else set()

    def piece_of(self, k, made):
        """the stepped piece of piece target k: a piece of the target web (its label or a cut of it) whose blocks meet
        R most, or None"""
        lb, R, r, P = self.pieces[k]
        best = None
        for n, (l_, reg_, pr_, np_, bl_) in enumerate(made):
            # em r35: a forced cut that equals the compiler's own cut is a no-op, and the stepped piece keeps the
            # compiler's piece label (spot_all: --piece _v_30#194 over #38's blocks steps as _v_30#38, edi). Such a
            # piece is another id of the same symbol, so match by name too; the label family wins a tie.
            fam = l_ == lb or l_.startswith(lb + '@')
            if not fam and name_of(l_) != name_of(lb): continue
            ov = len(bl_ & R)
            if ov and (best is None or (ov, fam) > best[0]): best = ((ov, fam), n)
        return None if best is None else best[1]

    def blocks_of(self, i):
        if i not in self._bo:
            S = self.S; lb = S[i]['label']
            qs = [b['npass'] for b in self.tr['blocks'] if b['npass'] <= S[i]['npass'] and lb in b['refs']]
            q = max(qs) if qs else None
            self._bo[i] = {int(b['num']) for b in self.tr['blocks'] if b['npass'] == q and lb in b['refs']} - {65535}
        return self._bo[i]

    def __call__(self, F, st, extra=None):
        S = self.S
        dprio = dict(st.prio); dben = {i: -S[i]['benefit'] for i in st.drop}
        # a serve delta (rz r102: memory targets): the piece's benefit raised by v, so the stepping serves it
        dben.update({i: v for i, v in (getattr(st, 'serve', None) or {}).items() if i not in dben})
        spl = sorted(getattr(st, 'split', ()) or (), key=repr)
        blk = sorted(getattr(st, 'block', ()) or ()); unn = sorted(getattr(st, 'unnote', ()) or ())
        # a piece-target copy (bf2 r6): an unnote '@copy:R' on the synthetic index len(S) + k
        pcopy = [(self.pieces[i - len(S)][0], tuple(sorted(self.pieces[i - len(S)][1])), w[len('@copy:'):])
                 for i, w in unn if i >= len(S) and w.startswith('@copy:')]
        unn = [(i, w) for i, w in unn if i < len(S)]
        touched = set(dprio) | set(dben) | {i for i, R, P in spl} | {i for i, r in blk} | {i for i, w in unn}
        key = self.key(st)
        if key in self.cache: return self.cache[key]
        if not touched:
            P0 = 1
        else:
            # the earliest pass a changed piece exists in (a raised piece can be served before its own worklist)
            P0 = min(self.F.born[i] for i in touched)
        if self.base_split():
            Pp = min(P for lb, R, P in self.base_split())
            P0 = min(P0, Pp) if touched else Pp
        last = 1 << 20; iend = len(S)
        if self.win:
            lo, hi = self.win; P0 = max(P0, lo); last = hi
            iend = next((i for i in range(len(S)) if S[i]['npass'] > hi), len(S))
        i0 = self.first.get(P0, 0)
        if i0 >= iend: i0 = iend
        M = Step2(self.tr, self.s2, dict(E={}, dprio=dprio, dben=dben, new=[],
                                         split=self.base_split() + [(S[i]['label'], tuple(R), P) for i, R, P in spl],
                                         block=[(S[i]['label'], r) for i, r in blk], unnote=[(S[i]['label'], w) for i, w in unn],
                                         pcopy=pcopy))
        try:
            step = M.run(last, start=i0)
        except Exception:
            step = []
        reg = {i: S[i]['reg'] for i in range(i0)}
        order = list(range(i0))
        by = collections.defaultdict(list)
        for o in step: by[o['label']].append(o)
        used = collections.Counter()
        pos = {}
        taken = set()
        for i in range(iend, len(S)):
            reg[i] = S[i]['reg']; pos[i] = (1 << 21) + i
        for i in range(i0, iend):
            lb = S[i]['label']; k = used[lb]; used[lb] += 1
            xs = by.get(lb, [])
            if k < len(xs):
                reg[i] = xs[k]['reg']; pos[i] = step.index(xs[k]); taken.add(id(xs[k]))
            else:
                reg[i] = None; pos[i] = 1 << 20
        # a trace piece the stepping cut differently: the stepped piece of the same symbol whose references overlap
        # its own most (the code that would carry the register)
        for i in range(i0, iend):
            if pos[i] != 1 << 20: continue
            mine = self.blocks_of(i)
            best = None
            for n, o in enumerate(step):
                if id(o) in taken or name_of(o['label']) != S[i]['name']: continue
                ob = M._made[o['label']]['R'] if o['label'] in M._made else {b for b, t, kd in (M.L.web(o['label'], o['npass'] - 1) or (0, {'refs': ()}))[1]['refs']}
                ov = len(mine & ob)
                if ov and (best is None or ov > best[0]): best = (ov, n, o)
            if best:
                reg[i] = best[2]['reg']; pos[i] = best[1]; taken.add(id(best[2]))
        if self.pieces:
            made = [(o['label'], o['reg'], o.get('prio'), o['npass'], self.piece_blocks(M, o)) for o in step]
            self.last[key] = made
            for k in range(len(self.pieces)):
                n = self.piece_of(k, made)
                reg[len(S) + k] = made[n][1] if n is not None else None
                pos[len(S) + k] = n if n is not None else 1 << 20
        order += sorted([i for i in pos if i >= i0], key=lambda i: (pos[i], i))
        self.cache[key] = (reg, order)
        return reg, order

    def key(self, st):
        S = self.S
        dprio = dict(st.prio); dben = {i: -S[i]['benefit'] for i in st.drop}
        dben.update({i: v for i, v in (getattr(st, 'serve', None) or {}).items() if i not in dben})
        spl = sorted(getattr(st, 'split', ()) or (), key=repr)
        blk = sorted(getattr(st, 'block', ()) or ()); unn = sorted(getattr(st, 'unnote', ()) or ())
        return (tuple(sorted(dprio.items())), tuple(sorted(dben.items())), tuple(spl), tuple(blk), tuple(unn), self.win,
                tuple(self.base_split()))


_SLOTOP = __import__('re').compile(r'^(?:dword|word|byte) ptr \[(?:ebp|esp) ?[+-] ?(?:0x[0-9a-f]+|\d+)\]$')
_REGOP = __import__('re').compile(r'^(e[abcd]x|e[sd]i|ebp|[abcd][lh])$')


_IMMOP = __import__('re').compile(r'^(-?0x[0-9a-f]+|-?\d+|<r>)$')
_REGS = lambda t: set(__import__('re').findall(r'\b(e[abcd]x|e[sd]i|ebp)\b', t))


def _disp(t):
    import re
    n = re.findall(r'([+-]) ?(0x[0-9a-f]+|\d+)\]', t)
    return sum(int(v, 0) * (1 if sg == '+' else -1) for sg, v in n) if n else 0


def _ops(t):
    p = t.split(' ', 1)
    return [x.strip() for x in p[1].split(',')] if len(p) > 1 else []


def extra_targets(f, tr, tgt0):
    """register-vs-memory facts inverse.targets omits (rz r102). inverse.targets only votes for pieces our trace
    serves with a register, through webs of ours; the solve then reads "0 deltas" although the image keeps some of
    our memory pieces in registers and some of our register pieces in memory.

      ours memory -> image R  an image candidate web (cls V) that no register-bound web of ours pairs with
                              (truthleads.match_webs) and whose reference lines fall mostly on the traced lines of one
                              memory piece (its own lines at the weight pass, else the trace's line list); unique best
      ours R -> image memory  a bound web of ours whose paired rows (same mnemonic, same operand count) name a frame
                              slot where ours names its register, on most of those rows

    -> ({served index: register or None (memory)}, {served index: reason}). deltasearch already treats a None target
    as "keep it out of registers" and a register target of an unserved piece through its serve / lift moves."""
    import re, binmodel, truth, truthleads, inverse
    Xo = binmodel.extract(f, 'ours'); Xi = binmodel.extract(f, 'image')
    if Xo is None or Xi is None:
        return {}, {}
    m, _ = truth.match_side(Xo, tr)
    o2i = truthleads.match_webs(Xo, Xi, f['rows'])
    S = tr['served']
    d = tr.get('_lineoff') or 0
    out = collections.defaultdict(collections.Counter)
    why = collections.defaultdict(list)
    pair = {c[0]: o[1] for fl, o, c in f['rows'] if o is not None and c is not None}
    R32 = inverse.R32
    for k, i in m.items():
        if i in tgt0 and tgt0[i] != S[i]['reg']:
            continue
        w = Xo['webs'][k]
        vm = vr = 0
        for j in w['refs']:
            ot = Xo['code'].ins[j][1]; it = pair.get(Xo['code'].ins[j][0])
            if it is None or it.split(' ')[0] != ot.split(' ')[0]:
                continue
            A, B = _ops(ot), _ops(it)
            if len(A) != len(B):
                continue
            for x, y in zip(A, B):
                if _REGOP.match(x) and R32.get(x, x) == w['reg']:
                    # the image names a frame slot or an immediate where ours names the register
                    if _SLOTOP.match(y) or _IMMOP.match(y): vm += 1
                    else: vr += 1
                elif '[' in x and '[' in y and w['reg'] in _REGS(x) and w['reg'] not in _REGS(y) and \
                        len(_REGS(y)) == len(_REGS(x)) and _disp(y) > _disp(x):
                    # a folded address: ours [R + k], the image [base + k'] with a larger displacement (the address
                    # is no candidate there: BasePop::exec's this+0x21d0 in ebp)
                    vm += 1
                elif '[' in x and w['reg'] in _REGS(x):
                    vr += 1
        if vm > vr:
            out[i][None] += vm
            why[i].append('%s web: %d paired rows name a slot, an immediate or a folded address (%d a register)' % (w['reg'], vm, vr))
            continue
        # the definition decides (a load's destination): when every other reference of the web sits on a textually
        # equal row, a use there can still name the other register through a reversed commutative / compare operand
        # order (veh_draw L332: `cmp ecx, edx` on both sides, global and faction swapped), so the per-row vote ties
        # and inverse.targets keeps ours. The paired definition's destination is the image's register.
        dif = [j for j in w['refs'] if pair.get(Xo['code'].ins[j][0]) not in (None, Xo['code'].ins[j][1])]
        # candidate webs only: a listing temporary (cls T) that match_side bound to a piece by line is regasg's
        # (give_hints L2816 `_site#2e`, exec L868 `local561#37` were such false targets)
        if w['cls'] == 'V' and len(dif) == 1 and dif[0] in w['defs'] and len(w['refs']) > 1:
            j = dif[0]; ot = Xo['code'].ins[j][1]; it = pair[Xo['code'].ins[j][0]]
            A, B = _ops(ot), _ops(it)
            if ot.split(' ')[0] == it.split(' ')[0] == 'mov' and len(A) == len(B) == 2 and A[1] == B[1] and \
                    _REGOP.match(A[0]) and _REGOP.match(B[0]) and R32.get(A[0], A[0]) == w['reg'] != R32.get(B[0], B[0]):
                out[i][R32.get(B[0], B[0])] += 1
                why[i].append('%s web: its only differing row is its load, into %s in the image (the uses are equal rows)' % (w['reg'], B[0]))
    own = {i: (inverse._own_lines(tr, i) or {l for l, _ in (s.get('lines') or ())}) for i, s in enumerate(S)}
    mem = [i for i, s in enumerate(S) if not s['reg'] and own[i]]
    # an image web is explained by any web of ours it pairs with in the same register (equal code; match_side may
    # leave that web unbound), or by a register-bound candidate web of ours
    explained = {q for k, q in o2i.items() if Xo['webs'][k]['reg'] == Xi['webs'][q]['reg'] or
                 (k in m and Xo['webs'][k]['cls'] == 'V')}
    eqi = {o[0] for fl, o, c in f['rows'] if fl == '  ' and o is not None}
    for q, v in enumerate(Xi['webs']):
        if v['cls'] != 'V' or q in explained:
            continue
        if all(Xi['code'].ins[j][0] in eqi for j in v['refs']):
            continue   # equal rows: our code names the same register there
        vl = collections.Counter(Xi['code'].lines[j] - d for j in v['refs'] if j in Xi['code'].lines)
        if not vl:
            continue
        # a constant piece only explains an image web that defines a constant (xor r,r / mov r,imm)
        kdef = all(re.match(r'(xor (\w+), \2|mov \w+, (0x[0-9a-f]+|-?\d+))$', Xi['texts'][j]) for j in v['defs']) and v['defs']
        # line sets must be alike (Jaccard >= 1/4): a global or a long-lived piece whose lines cover half the
        # function explains nothing by overlap alone
        jac = lambda i: len(set(vl) & own[i]) / float(len(set(vl) | own[i]))
        sc = sorted(((sum(n for l, n in vl.items() if l in own[i]), i) for i in mem
                     if (kdef or S[i].get('kind') != 'const') and jac(i) >= 0.25), reverse=True)
        if not sc or sc[0][0] * 2 <= sum(vl.values()) or (len(sc) > 1 and sc[1][0] == sc[0][0]):
            continue
        i = sc[0][1]
        out[i][v['reg']] += sc[0][0]
        why[i].append('image %s web (%d refs) on its lines' % (v['reg'], len(v['refs'])))
    res = {i: c.most_common(1)[0][0] for i, c in out.items() if i not in tgt0 or tgt0[i] == S[i]['reg']}
    return res, {i: '; '.join(why[i]) for i in res}


def outside_facts(f, tr, tgt):
    """register differences on rows the targets do not carry (rz r102): per web of ours, the paired rows (same shape)
    whose register at the web's operand position differs from the image's, by kind:
      temp     a listing temporary (binmodel cls T: regasg's round robin, rrinv; the replay never serves it)
      fixed    a fixed-register web
      unbound  a candidate web match_side binds to no served piece
      minority a web bound to a target piece whose majority vote is ours (the image splits or copies the piece:
               a re-split / coalescing fact; decode_frame's ebp copies)
    -> [(kind, label or '-', ours reg, {image reg: rows}, line)]"""
    import binmodel, truth, inverse
    Xo = binmodel.extract(f, 'ours')
    if Xo is None:
        return []
    m, _ = truth.match_side(Xo, tr)
    S = tr['served']
    pair = {c[0]: o[1] for fl, o, c in f['rows'] if o is not None and c is not None}
    out = []
    for w in Xo['webs']:
        rv = collections.Counter()
        for j in w['refs']:
            ot = Xo['code'].ins[j][1]; it = pair.get(Xo['code'].ins[j][0])
            if it is None or it == ot or inverse._shape(it) != inverse._shape(ot):
                continue
            to = [inverse.R32.get(x, x) for x in inverse._REGRX.findall(ot)]
            ti = [inverse.R32.get(x, x) for x in inverse._REGRX.findall(it)]
            if len(to) != len(ti):
                continue
            for x, y in zip(to, ti):
                if x == w['reg'] and y != x:
                    rv[y] += 1
        if not rv:
            continue
        i = m.get(w['k'])
        if w['cls'] == 'T': kind = 'temp'
        elif w['cls'] == 'F': kind = 'fixed'
        elif i is None: kind = 'unbound'
        elif i in tgt and tgt[i] != w['reg']: continue   # a target carries it
        else: kind = 'minority'
        out.append((kind, S[i]['label'] if i is not None else '-', w['reg'], dict(rv), Xo['code'].lines.get(w['first'])))
    return out


def explicit_targets(specs):
    """--target values (each a comma list of INDEX:REG or INDEX:mem) -> {served index: register or None (memory)}"""
    out = {}
    for spec in specs or ():
        for item in filter(None, (s.strip() for s in spec.split(','))):
            i, _, r = item.partition(':')
            if not r: sys.exit('step2 solve: --target %r: want INDEX:REG or INDEX:mem' % item)
            out[int(i)] = None if r == 'mem' else r
    return out


def piece_targets(specs, P):
    """--piece values LABEL:BLOCKS:REG|mem (BLOCKS: LO-HI or a +-list of numbers and LO-HI ranges, the weight-pass block
    numbers of the region) -> [(label, R, register or None, worklist P)]"""
    out = []
    for spec in specs or ():
        lb, bl, r = spec.rsplit(':', 2)
        R = set()
        for x in bl.split('+'):
            lo, _, hi = x.partition('-')
            R |= set(range(int(lo), int(hi or lo) + 1))
        out.append((lb, R, None if r == 'mem' else r, P))
    return out


def piece_moves(F, rp, st, ptg, reg, keep):
    """moves for piece targets not met in this state's replay: the stepped pieces that hold the target register over
    the piece's blocks (served before it, or instead of it) dropped or lowered under it, by their trace index (a holder
    the stepping made by a cut of a trace web takes that web's index: the delta acts on the web before the cut)"""
    S = F.S; N = len(S)
    made = rp.last.get(rp.key(st))
    if not made: return set()
    first = {}
    i0 = rp.first.get(rp.win[0], 0) if rp.win else 0
    for i in range(i0, N): first.setdefault(S[i]['label'], i)
    out = set()
    for i, R in ptg.items():
        if reg.get(i) == R: continue
        lb, B, r, P = rp.pieces[i - N]
        if 'copy' in keep and R is not None and (i, '@copy:' + R) not in st.unnote:
            # bf2 r6: the piece's register pick itself (no holder takes R; the class order or a note picks another):
            # an added copy gives the piece an own preference for R
            out.add(('unnote', i, '@copy:' + R))
        n = rp.piece_of(i - N, made)
        mine = made[n][4] if n is not None else B
        pr = made[n][2] if n is not None else None
        for m, (l_, reg_, pr_, np_, bl_) in enumerate(made):
            if m == n or not (bl_ & mine): continue
            j = first.get(l_.split('@', 1)[0])
            if j is None: continue
            if R is not None and reg_ == R and (n is None or m < n):
                if 'drop' in keep and j not in st.drop and S[j]['reg']: out.add(('drop', j, None))
                if 'prio' in keep and pr is not None and pr_ is not None and pr_ >= pr:
                    out.add(('prio', j, pr - pr_ - 1))
            elif R is not None and n is not None and reg_ == made[n][1] and m < n and 'prio' in keep and pr is not None and pr_ is not None:
                # a piece served before ours on the register ours takes when R is held: raising it over ours is no help,
                # lowering it under ours frees that register for ours (then the class order may pick R)
                if pr_ >= pr: out.add(('prio', j, pr - pr_ - 1))
            elif R is None and n is not None and made[n][1] and 'prio' in keep and pr_ is not None and pr is not None and m > n:
                # a memory target: a later holder raised over ours takes the register first
                out.add(('prio', j, pr - pr_ + 1))
    return out


def cmd_solve(a):
    import deltasearch as DS, truth, inverse
    addr = int(a.addr, 16)
    f = next((g for unit, ad, g in truth.corpus_iter(a.corpus, False) if ad == addr), None)
    if f is None: sys.exit('step2 solve: %s not in the corpus (or exact)' % a.addr)
    (unit, sym), tr = DS.load_fn(a.trace, f['sym'])
    s2 = pickle.load(open(a.s2, 'rb'))
    if [x['label'] for x in tr['served']] != [x['name'] for x in s2['serves']]:
        sys.exit('step2 solve: the tracecorpus and s2 serving orders differ (trace both from the same source)')
    F = passmodel.PFn(tr)
    DS.LINE_OFF[0] = DS.line_offset(f, tr)
    rp = Replay2(tr, s2)
    tt = inverse.targets(f, tr)
    if not tt: sys.exit('step2 solve: no image targets')
    if os.environ.get('STEP2_VFIRST', '1') != '0':
        # candidate webs vote first (rz r102): match_side also binds listing temporaries (binmodel cls T, regasg's
        # load-and-use webs) to a served piece of the same register and line, and their votes outnumber the piece's
        # own web (give_hints' site_i SR offset tmpf6e#41: edi in the image, 4 T webs for ecx; veh_draw _faction#bb).
        # A piece with a candidate-web vote takes that vote; pieces voted for only by temporaries keep theirs.
        ms0 = truth.match_side
        truth.match_side = lambda X, t: (lambda r: ({k: i for k, i in r[0].items() if X['webs'][k]['cls'] != 'T'}, r[1]))(ms0(X, t))
        try:
            ttv = inverse.targets(f, tr)
        finally:
            truth.match_side = ms0
        if ttv:
            for i, r in ttv[0].items():
                if tt[0].get(i) != r:
                    print('  candidate-web vote %s: %s -> %s' % (tr['served'][i]['label'], tt[0].get(i), r))
            tt = ({**tt[0], **ttv[0]}, tt[1])
    def window(a, tt):
        inwin = lambda i: True
        if a.passes or a.lines:
            inl = lambda i: True
            if a.lines:
                l0, l1 = (int(x) for x in a.lines.split('-')); off = DS.LINE_OFF[0]
                # a target belongs to the region when at least half of its reference lines are in it (a long web with a
                # reference there, e.g. faction_id, would widen the window to the whole function), or when the trace
                # gets it wrong and it has a reference there (plan at enemy_move's L_56ed87 is a long web)
                inl0 = lambda i: (lambda ls: ls and 2 * sum(1 for l in ls if l0 <= l + off <= l1) >= len(ls))([l for l, _ in F.S[i]['lines']])
                anyl = lambda i: any(l0 <= l + off <= l1 for l, _ in F.S[i]['lines'])
                bad0 = {i for i in tt[0] if tt[0][i] != F.S[i]['reg'] and anyl(i)}
                inl = lambda i: i in bad0 or inl0(i)
            if a.passes:
                lo, hi = (int(x) for x in a.passes.split('-'))
            else:
                # the window is set by the wrong targets there (else the agreeing ones)
                near = sorted(bad0) or [i for i in tt[0] if inl0(i)]
                if not near: sys.exit('step2 solve: no image target has a line in %s' % a.lines)
                lo = max(1, min(F.S[i]['npass'] for i in near) - a.margin); hi = max(F.S[i]['npass'] for i in near) + a.margin
                print('  window: %d targets on lines %s, passes %d-%d: %s' % (len(near), a.lines, lo, hi, ', '.join(
                    '%s@%d' % (F.S[i]['label'], F.S[i]['npass']) for i in sorted(near, key=lambda i: F.S[i]['npass']))))
            rp.win = (lo, hi)
            inwin = lambda i: lo <= F.S[i]['npass'] <= hi and inl(i)
            tt = ({i: r for i, r in tt[0].items() if inwin(i)},) + tuple(tt[1:])
            print('  window passes %d-%d: %d targets (%s); serves %d-%d of %d stepped' % (lo, hi, len(tt[0]),
                  ', '.join('%s@%d %s->%s' % (F.S[i]['label'], F.S[i]['npass'], F.S[i]['reg'], r) for i, r in sorted(tt[0].items())[:12]),
                  rp.first.get(lo, 0), next((i for i, s_ in enumerate(F.S) if s_['npass'] > hi), len(F.S)), len(F.S)))
        reg0, order0 = rp(F, DS.State())
        tgt = {i: r for i, r in tt[0].items() if F.S[i]['reg'] and reg0.get(i) == F.S[i]['reg']}
        bad = [i for i in tt[0] if i not in tgt]
        xt, xwhy = ({}, {}) if os.environ.get('STEP2_XTGT', '1') == '0' else extra_targets(f, tr, tt[0])
        # --target IDX:REG|mem (gt r105's s2x.py): targets the vote cannot give, by served index (a piece the image
        # leaves unserved as an immediate, e.g. TexHeap::configure's `const 0#3`); kept whatever the window
        xt, xwhy = dict(xt), dict(xwhy)
        for i, r in explicit_targets(a.target).items():
            xt[i] = r; xwhy[i] = 'explicit (--target)'
        for i, r in sorted(xt.items()):
            if not inwin(i) and xwhy.get(i) != 'explicit (--target)': continue
            if reg0.get(i) == F.S[i]['reg']:
                tgt[i] = r
                print('  extra target %s: ours %s -> image %s (%s)' % (F.S[i]['label'], F.S[i]['reg'] or 'memory',
                                                                      r or 'memory', xwhy[i]))
            elif xwhy.get(i) == 'explicit (--target)' and a.force_target:
                # --force-target: an explicit target whose piece the no-edit replay gets wrong (replay register differs
                # from the trace's) is kept anyway, scored from the replay's register; the search can still find the
                # deltas that move it (a replay error on the piece itself, not on its neighbours)
                tgt[i] = r
                print('  forced target %s: ours %s (replay %s) -> image %s' % (F.S[i]['label'], F.S[i]['reg'] or 'memory',
                                                                            reg0.get(i) or 'memory', r or 'memory'))
            else:
                if xwhy.get(i) == 'explicit (--target)':
                    print('  explicit target left out %s: ours %s, no-edit replay %s (use --force-target)' % (
                        F.S[i]['label'], F.S[i]['reg'] or 'memory', reg0.get(i) or 'memory'))
                bad.append(i)
        if a.piece:
            # piece targets (bf2 r105): a web the trace leaves in memory over a region gets a piece there (a split delta
            # every state carries, cut in the window's first pass) that the image serves to REG
            lo_ = rp.win[0] if rp.win else None
            if lo_ is None: sys.exit('step2 solve: --piece needs --passes (the pass the web is cut in)')
            if a.piece_perweb: os.environ['STEP2_PIECEPW'] = '1'
            if a.piece_live: os.environ['STEP2_LRCUT'] = '1'
            rp.pieces = piece_targets(a.piece, None if a.piece_natural else lo_)
            N_ = len(F.S)
            for k, (lb, R, r, P) in enumerate(rp.pieces):
                tgt[N_ + k] = r
                print('  piece target %d: %s %s blocks %d-%d (%d) -> image %s' % (
                    N_ + k, lb, 'no forced cut, a stepped cut piece over' if P is None else 'cut in pass %d at' % P,
                    min(R), max(R), len(R), r or 'memory'))
        if os.environ.get('STEP2_TPIECE_TGT', '0') != '0':
            # off by default: over the suite these targets are noisy in large functions (enemy_strategy 350/350 ->
            # 342/351, battle_fight 334 -> 324 within the budget); turn on for one function (on_status, NSP)
            # rg r105: a listing T web that the trace has no regasg temporary for but match_side binds to a served piece
            # of its register is the allocator's (a CSE temporary / local): its image register is a target the vote
            # missed (NSP tmp26b#21 eax -> edx: the lea of the 200-scale product)
            import tempinv, rrinv
            try:
                _, _, _, seq_, _, Xo_, _ = rrinv.load(a.trace, a.corpus, addr)
            except SystemExit:
                seq_, Xo_ = None, None
            if Xo_ is not None:
                for i, r in sorted(tempinv.piece_targets(dict(rows=tempinv.classify(f, tr, seq_, Xo_))).items()):
                    if i in xt or not F.S[i]['reg'] or (i in tgt and tgt[i] != F.S[i]['reg']):
                        continue   # a target that already moves the piece wins; one that keeps ours is overridden
                    if i in tgt:
                        print('  T-piece override %s: the vote keeps ours %s, its T web\'s differing rows say %s' % (
                            F.S[i]['label'], F.S[i]['reg'], r))
                    if reg0.get(i) == F.S[i]['reg']:
                        tgt[i] = r
                        print('  T-piece target %s: ours %s -> image %s (a T web the allocator coloured; tempinv)' % (
                            F.S[i]['label'], F.S[i]['reg'], r))
                    else:
                        bad.append(i)
                if os.environ.get('STEP2_TSHIFT', '1') != '0':   # (only under STEP2_TPIECE_TGT=1)
                    # rg r105: a piece whose defining instruction the scheduler moved (the row pairing pairs it with a
                    # store): the image's same instruction a few rows away names its register (on_status sym116e)
                    for i, (r, ot, key) in sorted(tempinv.shifted_targets(f, tr, Xo_).items()):
                        if i in xt or not F.S[i]['reg'] or (i in tgt and tgt[i] != F.S[i]['reg']):
                            continue
                        if reg0.get(i) == F.S[i]['reg']:
                            tgt[i] = r
                            print('  shifted-def target %s: ours %s -> image %s (`%s`; tempinv)' % (F.S[i]['label'], F.S[i]['reg'], r, ot))
                        else:
                            bad.append(i)
        # step 1's replay for comparison: what the step-1 inverse reaches with the same move kinds
        keep = set(a.kinds.split(','))
        if not hasattr(DS, '_moves0'): DS._moves0 = DS.moves   # (a sweep's later windows: not the previous moves2)
        real_moves = DS._moves0
        DS.run = rp
        def moves2(F_, st, tgt_, reg, order, nfirst=3):
            # step-1 moves of the kept kinds, plus priority moves across worklists: under step 2 a priority delta moves the
            # piece over pass ends (the stepping decides where it is served), so a pair in different worklists is sized
            # like a pair in one
            ptg = {i: r for i, r in tgt_.items() if i >= len(F_.S)}
            tgt_ = {i: r for i, r in tgt_.items() if i < len(F_.S)}
            out = {m for m in real_moves(F_, st, tgt_, reg, order, nfirst) if m[0] in keep}
            if ptg: out |= piece_moves(F_, rp, st, ptg, reg, keep)
            dis, inv, pairs = inverse.involved(F_, tgt_, reg, order, nfirst)
            if 'prio' in keep:
                for x, y, rel, why in pairs:
                    if x in st.drop or y in st.drop: continue
                    need = DS.eff(F_, st, y) - DS.eff(F_, st, x) + (0 if F_.S[x]['key'] > F_.S[y]['key'] else 1)
                    if need > 0:
                        out.add(('prio', x, need)); out.add(('prio', y, -need))
            if 'copy' in keep:
                # the IL edit "add a copy": the piece gains a copy preference for the image's register (a tie-level
                # score term; ef r87)
                for i in dis:
                    R = tgt_.get(i)
                    if R and F_.S[i]['reg'] and R != reg.get(i) and (i, DS.COPY + R) not in st.unnote:
                        out.add(('unnote', i, DS.COPY + R))
            if 'prio' in keep:
                for i in dis:   # the target over / under the trigger of its own and the previous worklist
                    P = F_.S[i]['npass']
                    for q in (P - 1, P):
                        t = next((j for j in range(len(F_.S)) if F_.S[j]['npass'] == q and F_.S[j]['split']), None)
                        if t is None or t == i: continue
                        need = DS.eff(F_, st, t) - DS.eff(F_, st, i) + (0 if F_.S[i]['key'] > F_.S[t]['key'] else 1)
                        if need > 0: out.add(('prio', i, need))
                        elif need < 0: out.add(('prio', i, need - 1))
            if rp.win:
                # window mode: no deltas on pieces served before the window (their registers are the trace's); a piece
                # born earlier and served in the window takes its delta from the window's first pass on
                ix = lambda i: i if isinstance(i, tuple) else (i,)
                i0 = rp.first.get(rp.win[0], 0)
                out = {m for m in out if all(not isinstance(x, int) or x >= i0 for x in ix(m[1]))}
            return sorted(out, key=repr)
        DS.moves = moves2
        # an unserved (memory) target has no base register set: involved() reads its registers' order from it, so it
        # sees only served targets; the serve / lift moves for the rest come from deltasearch.moves itself
        if not hasattr(inverse, '_involved0'): inverse._involved0 = inverse.involved
        inv0 = inverse._involved0
        inverse.involved = lambda F_, tgt_, *r, **k: inv0(F_, {i: R for i, R in tgt_.items() if F_.base[i] is not None}, *r, **k)
        res = DS.search(F, tgt, a.beam, a.depth, a.budget)
        for nm_, rr_ in (('no edit', res['root']), ('best', res['best'])):
            for k, (lb, R, r, P) in enumerate(rp.pieces):
                print('  piece target %s (%s): %s -> image %s' % (lb, nm_, rr_[2].get(len(F.S) + k) or 'memory', r or 'memory'))
        tgt_all = tgt
        tgt = {i: r for i, r in tgt.items() if i < len(F.S)}
        print(DS.report(F, tgt, res, '%s %s %s: step-2 inverse (deltas %s replayed through the pass ends and re-cuts they '
                        'cause); fe rows %s; %d targets left out (the no-edit stepping misses them)' % (
                            a.addr, unit, sym[:60], a.kinds, f['diff'], len(bad)), realize_on=False))
        ag, st, reg, order, _ = res['best']
        of = outside_facts(f, tr, tgt)
        if of and os.environ.get('STEP2_TPIECE', '1') != '0':
            # rg r105: the `temp` kind split by the trace (tempinv): regasg temporaries with their pick event and lever
            # class; T webs the allocator coloured (`piece`, now targets) and webs made after regasg (`other`)
            import tempinv
            try:
                tres = tempinv.analyse(a.trace, a.corpus, addr)
            except SystemExit:
                tres = None
            if tres is not None:
                ktmp = {(r['line'], r['reg']): r for r in tres['rows']}
                of2 = []
                for k, lb, r, rv, ln in of:
                    if k == 'temp' and (ln, r) in ktmp:
                        t = ktmp[(ln, r)]
                        k = 'regasg' if t['kind'] == 'regasg' else ('tpiece' if t['kind'] == 'piece' else 'tother')
                        if t['kind'] == 'regasg':
                            lb = '#%d %s %s' % (t['seq'], '/'.join(t['lever']), ','.join('%s%s' % (e[0], ':' + e[1] if e[1] else '') for e in t['events'][:2]))
                        elif t['kind'] == 'piece':
                            lb = t['label']
                    of2.append((k, lb, r, rv, ln))
                of = of2
                print('  regasg levers: tempinv.py explain %s %s %s' % (a.trace, a.corpus, a.addr))
        if of:
            kc = collections.Counter(k for k, *_ in of)
            print('  outside the targets (register rows no target carries): %s' % ', '.join('%s %d' % x for x in kc.most_common()))
            for k, lb, r, rv, ln in sorted(of, key=lambda x: (x[0], x[4] or 0))[:a.show]:
                print('    %-8s %-30s ours %s -> image %s  L%s' % (k, lb, r, ','.join('%s x%d' % x for x in sorted(rv.items())), ln))
        if st.cost():
            # what the delta set does to the pass ends: the re-splits whose trigger or cut set differ from the trace
            P0 = min([F.born[i] for k, i, v in st.items() if i < len(F.S)] or [rp.win[0] if rp.win else 1])
            dben = {i: -F.S[i]['benefit'] for i in st.drop}
            dben.update({i: v for i, v in st.serve.items() if i not in dben})
            M = Step2(tr, s2, dict(E={}, dprio=dict(st.prio), dben=dben, new=[],
                                   split=rp.base_split() + [(F.S[i]['label'], tuple(R), P) for i, R, P in st.split],
                                   block=[(F.S[i]['label'], r) for i, r in st.block], unnote=[(F.S[i]['label'], w) for i, w in st.unnote if i < len(F.S)],
                                   pcopy=[(rp.pieces[i - len(F.S)][0], tuple(sorted(rp.pieces[i - len(F.S)][1])), w[len('@copy:'):])
                                          for i, w in st.unnote if i >= len(F.S) and w.startswith('@copy:')]))
            if rp.win: P0 = max(P0, rp.win[0])
            last = rp.win[1] if rp.win else 1 << 20
            step = M.run(last, start=rp.first.get(P0, 0))
            base = Step2(tr, s2); step0 = base.run(last, start=rp.first.get(P0, 0))
            ends = lambda xs: [(o['npass'], o['label'], tuple(sorted(o.get('starved') or ())), len(o.get('walk') or ())) for o in xs if o['split']]
            e0, e1 = ends(step0), ends(step)
            print('  pass ends from pass %d: no edit %d, with the set %d' % (P0, len(e0), len(e1)))
            for x in e1:
                if x not in e0: print('    new   pass %d ends at %s (starves %s; %d walk markers)' % (x[0], x[1], ','.join(x[2]) or '-', x[3]))
            for x in e0:
                if x not in e1: print('    gone  pass %d end at %s' % (x[0], x[1]))
            news = [o for o in step if is_cut(o['label']) or o['label'] not in {s_['label'] for s_ in F.S}]
            for o in news[:a.show]:
                print('    new piece %-30s pass %d -> %s' % (o['label'], o['npass'], o['reg']))
        if a.json:
            json.dump(DS.as_json(F, tgt, res), open(a.json, 'w'), indent=1)

    if a.sweep:
        # one solve per pass window of the targets the trace gets wrong (targets computed once): windows of at most
        # --sweep passes, cut where the wrong targets leave a gap; each runs with --budget
        wrong = sorted({F.S[i]['npass'] for i in tt[0] if tt[0][i] != F.S[i]['reg']})
        wins = []
        for q in wrong:
            if wins and q - wins[-1][0] < a.sweep: wins[-1][1] = q
            else: wins.append([q, q])
        print('sweep: %d wrong targets in %d windows: %s' % (sum(1 for i in tt[0] if tt[0][i] != F.S[i]['reg']), len(wins),
              ' '.join('%d-%d' % (lo, hi) for lo, hi in wins)))
        for lo, hi in wins:
            if a.sweep_from and hi < a.sweep_from: continue
            if a.sweep_to and lo > a.sweep_to: continue
            a.passes = '%d-%d' % (max(1, lo - a.margin), hi + a.margin); a.lines = None; a.json = None
            print('\n=== window %s' % a.passes, flush=True)
            try:
                window(a, tt)
            except Exception as ex:
                print('  window %s failed: %r' % (a.passes, ex))
            sys.stdout.flush()
        return
    window(a, tt)


# ------------------------------------------------------------------ commands
def cmd_trace(a):
    import pwlog, resplit
    T = pwlog.T
    # xF: the walk's marker post-pass 0x10724f3c turns a source operand of a split tuple into a memory operand and
    # carries its web instead of the marker's other webs (BACKEND 114): tuple ebx, the web ebp
    pwlog.HOOKS = pwlog.HOOKS + [
        'aG 16151 - [esp+30] [esp+2c] [[esp+2c]+4] [[esp+2c]+10] [[esp+48]+6c] [esp+14] [esp+28] [esp+64] [esp+90] [esp+60]',
        'xF 250d9 - ebx [[esp+10]] ' + T.cand('ebp'),
        # pP (ef2 r90): the post-pass's per-marker test 0x1072505d, reached when the marker set meets Z: the split tuple
        # and its flag word [t+10] (byte +0x12 must be exactly 1 for the operand transform)
        'pP 2505d - ebx [ebx+10]',
        # the range walk's byte path (ef2 r90, 0x10716494..0x1071653a, 0x1074cf61): bY the byte test (tuple, the count
        # [esp+58], tuple flags; reached when the piece is live into the block and a byte value is present); bR the
        # walked piece's class cut to [0x107ac190] (no marker); bC a byte cut through 0x1074cf61 (count 3, piece class
        # outside [0x107ac190]) or directly (count > 3); in 0x1074cf61 bW a live web's class cut to [0x107ac190] and
        # bM a web the byte marker carries
        'bY 16494 - [esp+2c] [esp+58] [[esp+2c]+10] [esp+30]',
        'bR 164ce - [esp+2c] ' + T.cand('[esp+30]'),
        'bC 164e0 - edi [esp+58]',
        'bC 8e697 - [esp+2c] [esp+58]',
        'bW 4d0c5 - ebp ' + T.cand('esi'),
        'bM 4d06a - ebp ' + T.cand('esi'),
        # the edge reloads of 0x10711a56 (g1e r1): tuple, web id, the block it is put in (an edge block made by
        # 0x10713cd3 numbers 65535; its successor), the predecessor whose exit the reload serves. eR at 0x10711d13
        # (just before 0x10711d16 flags the destination [op+0x11] |= 0x80; web id esi), eR at 0x10711d6a (the
        # 0x10715074 path before 0x10711d71; the candidate in edi)
        'eR 11d13 - eax esi ebp [ebp+6c] [[[ebp+8]+8]+6c] [esp+24] [[esp+24]+6c] ' + T.cand('[[eax+1c]+18]'),
        'eR 11d6a - eax [[[eax+1c]+18]+1c] ebp [ebp+6c] [[[ebp+8]+8]+6c] [esp+24] [[esp+24]+6c] ' + T.cand('[[eax+1c]+18]'),
        # 0x10724dc7 (a +6 & 1 revisit split) at an edge reload of the web: web id, the predecessor block of the
        # reload's block that gets the marker, the reload's block, the reload tuple, the marker position node
        'rV 24e43 - ebx esi [esi+6c] [esp+10] [[esp+10]+6c] ebp ecx ' + T.cand('[esp+14]')]
    # the SP3 back end's addresses of the hooks above (ef3 r93: c2match.py RTM -> SP3, unique 6-grams). Without them
    # an SP3 unit (jackal/*) traced no gates, byte path, post-pass or edge reloads, and the model's walk found no
    # demand = regs tuple (polygon serve 9, NetSessionPickerWin::initialize serve 22: traced walk cuts, no gate)
    pwlog.SP3D.update({0x16151: 0x23f49, 0x250d9: 0x40221, 0x2505d: 0x401a5, 0x16494: 0x2428c, 0x164ce: 0x242c6,
                       0x164e0: 0x242d8, 0x8e697: 0x8e877, 0x4d0c5: 0x4c684, 0x4d06a: 0x4c629, 0x11d13: 0x21151,
                       0x11d6a: 0x211a8, 0x24e43: 0x3ff8b})
    log = pwlog.run(a.lane, a.unit, a.addr, a.tag, a.src, not a.reuse, memory=a.memory_operands)
    d = pwlog.parse(log)
    if a.memory_operands:
        pwlog.validate_memory_capture(d)
    d['col'] = resplit.collect(log, order=True)
    g = []; k = -1; xf = []; pp = []; by = []; names = {}
    # the worklist state step 2 reads at a divergence (g1d r1): each pick's flags [cand+4], each re-split's batch
    # (sx/bt) and the weight passes each web was inserted into the worklist at (0x15922)
    pf = []; bat = []; ins = {}; npass = 0
    er = []; rv = []; idlab = {}   # edge reloads and 0x10724dc7's marker sites (g1e r1); web id -> latest label
    for name, v in T.parse(log):
        if name == 'new': T.newgen(v, names)
        if name == 'class': npass += 1
        elif name == 'sx': bat.append((k, []))
        elif name == 'bt' and bat: bat[-1][1].append(names.get(v[0], '?%x' % (v[0] or 0)))
        if name in ('refd', 'refs'): T.label(T.Cand(v[3:]), names)
        elif name == 'ins': ins.setdefault(T.label(T.Cand(v[1:]), names), []).append(npass)
        if name == 'pick': k += 1; c_ = T.Cand(v); pf.append((T.label(c_, names), c_.flags or 0))
        elif name == 'aG' and k >= 0:
            cp, tp, op, f10, blk, c14, c28, c64, c90, c60 = (list(v) + [None] * 10)[:10]
            # c60 ([esp+60], ef2 r90): the scan's count of register-less candidate operands with flag +0x11 & 0x10
            # clear (constants in), the split path's extra-web counter before its constant loop (0x10716327)
            g.append(dict(serve=k, cand=cp, t=tp, op=(op or 0) & 0xffff, flag=((f10 or 0) >> 16) & 0xff,
                          block=(blk or 0) & 0xffff, demand=(c64 or 0) + max(c14 or 0, c28 or 0), regs=c90,
                          c14=c14 or 0, c28=c28 or 0, c60=c60))
        elif name == 'xF' and k >= 0:
            xf.append(dict(serve=k, t=v[0], web=T.label(T.Cand(v[2:]), names)))
        elif name in ('bY', 'bC') and k >= 0:
            by.append(dict(kind=name, serve=k, npass=npass, t=v[0], count=v[1], b12=((v[2] or 0) >> 16) & 0xff if name == 'bY' else None))
        elif name in ('bR', 'bW', 'bM') and k >= 0:
            by.append(dict(kind=name, serve=k, npass=npass, t=v[0], web=T.label(T.Cand(v[1:]), names)))
        elif name == 'pP' and k >= 0:
            pp.append(dict(serve=k, t=v[0], b12=((v[1] or 0) >> 16) & 0xff))
        elif name == 'eR':
            t, wid, b, bn, sn, pb, pn = v[:7]; c_ = T.Cand(v[7:])
            # before allocation (0x10711d13) the destination's candidate is a shared dummy: the label by web id
            lab = T.label(c_, names) if c_.num == wid else idlab.get(wid)
            er.append(dict(serve=k, npass=npass, seq=len(er) + len(rv), t=t, wid=wid, label=lab, block=b, bnum=(bn or 0) & 0xffff,
                           succ=(sn or 0) & 0xffff, pred=pb, pnum=(pn or 0) & 0xffff, cand=c_.ptr))
        elif name == 'rV':
            wid, pb, pn, b, bn, t, pos = v[:7]; c_ = T.Cand(v[7:])
            rv.append(dict(serve=k, npass=npass, seq=len(er) + len(rv), wid=wid, label=T.label(c_, names), pred=pb, pnum=(pn or 0) & 0xffff,
                           block=b, bnum=(bn or 0) & 0xffff, t=t, pos=pos))
        if name in ('refd', 'refs', 'pick', 'ins'):
            c_ = T.Cand(v[3:] if name in ('refd', 'refs') else v[1:] if name == 'ins' else v)
            if c_.num is not None: idlab[c_.num] = names.get(c_.ptr)
    d['gates'] = g; d['xf'] = xf; d['pp'] = pp; d['byte'] = by; d['pflags'] = pf; d['batches'] = bat; d['ins'] = ins; d['edge'] = er; d['rv'] = rv
    out = re.sub(r'\.log(?:\.gz)?$', '.s2.pkl', log)
    pickle.dump(d, open(out, 'wb'))
    print('%s: %d serves, %d gate records, %d at demand = regs, %d post-pass operand transforms, %d edge reloads, %d revisit edge markers' % (out, len(d['serves']), len(g), sum(1 for x in g if x['demand'] == x['regs']), len(xf), len(er), len(rv)))


def match_trace(tr, s2, step, made, i0, regonly=True):
    """agreement of a stepping with the trace's own serves from i0: pieces matched by label, else by (name, reference
    blocks)"""
    S = tr['served']
    stepped = collections.defaultdict(list)
    for o in step:
        lb = o['label']
        if lb in made and is_cut(lb): lb = (name_of(made[lb]['parent']), frozenset(made[lb]['R']))
        stepped[lb].append(o)
    if regonly:   # a pushed piece (0x1071715c) is picked twice: the no-register visit is not a register serve
        for lb, xs in stepped.items():
            stepped[lb] = [o for j, o in enumerate(xs) if o['reg'] or not any(y['reg'] and y['npass'] == o['npass'] for y in xs[j + 1:])]
            if os.environ.get('STEP2_MATCHREG', '1') == '1':
                # STEP2_MATCHREG (ef4 r98, metric): the trace side counts register serves only, so a no-register visit
                # that a later register serve of the same label follows (a first visit at an earlier pass, flagged
                # and left in memory) is no register assignment either: control_turn const 3#d, None at pass 9 and
                # esi at pass 12 (both as traced) was paired pass 9 <-> pass 12
                xs = stepped[lb]
                stepped[lb] = [o for j, o in enumerate(xs) if o['reg'] or not any(y['reg'] for y in xs[j + 1:])]
    used = collections.Counter(); ok = bad = miss = 0; bads = []; misses = []
    for i in range(i0, len(S)):
        lb = S[i]['label']
        if regonly and not S[i]['reg']: continue
        if lb not in stepped:
            qs = [b['npass'] for b in tr['blocks'] if b['npass'] <= S[i]['npass'] and lb in b['refs']]
            if qs:
                q = max(qs)
                lb = (S[i]['name'], frozenset(int(b['num']) for b in tr['blocks'] if b['npass'] == q and lb in b['refs']) - {65535})
        k = used[lb]; used[lb] += 1
        xs = stepped.get(lb, [])
        if k >= len(xs): miss += 1; misses.append(S[i]['label']); continue
        if xs[k]['reg'] == S[i]['reg']: ok += 1
        else: bad += 1; bads.append('%s %s->%s' % (S[i]['label'], S[i]['reg'], xs[k]['reg']))
    return ok, bad, miss, bads, misses


def cmd_check(a):
    tr = pickle.load(open(a.trace, 'rb'))
    if a.sym: tr = tr[a.sym]
    elif 'served' not in tr: tr = next(iter(tr.values()))
    s2 = pickle.load(open(a.s2, 'rb'))
    S = tr['served']
    if [s['label'] for s in S] != [s['name'] for s in s2['serves']]:
        print('warning: the tracecorpus serves and the s2 serves differ (%d / %d)' % (len(S), len(s2['serves'])))
    starts = {}
    for i, s in enumerate(S): starts.setdefault(s['npass'], i)
    tot = collections.Counter()
    for P, i0 in sorted(starts.items()):
        if a.from_ and P < a.from_: continue
        if a.only and P != a.only: continue
        res = {}
        for kind in (('base', 'step2') if not a.no_base else ('step2',)):
            if kind == 'base':
                Pr = Predict(tr, s2['col'], None); Pr.cross = True; Pr._crossing = lambda i0=i0: i0
                made = {}
                orig = Pr._new_piece
                def np_(pc, p, orig=orig, made=made): made[pc['label']] = dict(parent=pc['parent'], R=set(pc['R'])); orig(pc, p)
                Pr._new_piece = np_
                try: step = Pr.run(1 << 20)
                except Exception as e: res[kind] = 'error %r' % e; continue
            else:
                Pr = Step2(tr, s2, None, traced_carry=a.traced_carry)
                try: step = Pr.run(1 << 20, start=i0)
                except Exception as e:
                    import traceback; traceback.print_exc(); res[kind] = 'error %r' % e; continue
                made = Pr._made
            ok, bad, miss, bads, misses = match_trace(tr, s2, step, made, i0)
            tot[kind, 'ok'] += ok; tot[kind, 'n'] += ok + bad + miss
            res[kind] = '%d/%d (differ %d, unmatched %d)%s' % (ok, ok + bad + miss, bad, miss, (' ' + ' '.join(bads[:a.show]) + ' | ' + ' '.join(misses[:a.show])) if a.show else '')
            if a.verbose and kind == 'step2':
                for o in step:
                    print('    P%-3d %-28s %-5s prio %5s ben %4s %s%s' % (o['npass'], o['label'], o['reg'], o['prio'], o['benefit'],
                          ('STARVE ' + ','.join(o['starved']) + ' ') if o.get('starved') else '',
                          ('WALK ' + ' '.join('%x:%s' % (t, ','.join(ws)) for t, ws, loc in o['walk'])) if o.get('walk') else ''))
                for e in Pr.events: print('    event', e)
        print('pass %3d (index %4d): %s' % (P, i0, '  |  '.join('%s %s' % kv for kv in res.items())))
    for kind in ('base', 'step2'):
        if tot[kind, 'n']: print('%s: %d of %d serve outcomes over all starting passes' % (kind, tot[kind, 'ok'], tot[kind, 'n']))


def cmd_walks(a):
    s2 = pickle.load(open(a.s2, 'rb'))
    flat = [t for sv in s2['col'][1] for t in sv]
    G = collections.defaultdict(list)
    for x in s2['gates']: G[x['serve']].append(x)
    c = collections.Counter()
    for k, s in enumerate(s2['serves']):
        t = flat[k]
        walk = {m[5] for m in t.get('mk', []) if m[2] == 'walk'}
        hits = {x['t'] for x in G[k] if x['demand'] == x['regs'] and not x['flag'] & 1}
        c['serves'] += 1
        c['walk-marker serves'] += bool(walk)
        c['walk markers at a hit tuple'] += len(walk & hits)
        c['walk markers elsewhere'] += len(walk - hits)
        c['hits without marker'] += len(hits - walk)
        c['re-splits'] += s['split']
        c['re-splits with a walk marker'] += bool(walk) and s['split']
        c['walk marker, no re-split'] += bool(walk) and not s['split']
    for k, v in c.items(): print('%-32s %d' % (k, v))


def main():
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    t = sp.add_parser('trace'); t.add_argument('lane'); t.add_argument('unit'); t.add_argument('addr'); t.add_argument('tag'); t.add_argument('--src')
    t.add_argument('--reuse', action='store_true', help='parse an existing TAG.log again instead of tracing')
    t.add_argument('--memory-operands', action='store_true',
                   help='capture RTM memory operand slots and forwarding decisions for fold-model diagnostics')
    c = sp.add_parser('check'); c.add_argument('trace'); c.add_argument('s2'); c.add_argument('--sym')
    c.add_argument('--from', dest='from_', type=int); c.add_argument('--only', type=int); c.add_argument('--show', type=int, default=0)
    c.add_argument('--verbose', action='store_true'); c.add_argument('--traced-carry', action='store_true'); c.add_argument('--no-base', action='store_true')
    w = sp.add_parser('walks'); w.add_argument('s2')
    v = sp.add_parser('solve'); v.add_argument('trace'); v.add_argument('corpus'); v.add_argument('addr'); v.add_argument('s2')
    v.add_argument('--kinds', default='prio,drop,split'); v.add_argument('--beam', type=int, default=12); v.add_argument('--depth', type=int, default=6)
    v.add_argument('--budget', type=float, default=300); v.add_argument('--json'); v.add_argument('--show', type=int, default=12)
    v.add_argument('--passes', help='step only this pass window LO-HI (the rest keeps the trace); targets inside it only')
    v.add_argument('--lines', help='targets with a source line in A-B (absolute unit lines); the pass window around them')
    v.add_argument('--force-target', action='store_true', help='keep explicit targets the no-edit replay gets wrong')
    v.add_argument('--piece', action='append', default=[], help='piece target LABEL:BLOCKS:REG|mem (bf2 r105): cut web LABEL at blocks BLOCKS (LO-HI or a +-list) in the --passes window\'s first pass and want the piece there in REG; repeatable')
    v.add_argument('--piece-perweb', action='store_true', help='--piece cut by the per-web placer (as a starved web of a re-split with fewer than 3 starved webs) instead of at the block boundary of BLOCKS: marker-granular pieces (STEP2_PIECEPW=1)')
    v.add_argument('--piece-live', action='store_true', help='--piece BLOCKS is the piece\'s live block set: the web (an exact label in the worklist at the --passes window\'s first pass) is cut only on the flow edges crossing BLOCKS that it is live across (STEP2_LRCUT=1)')
    v.add_argument('--piece-natural', action='store_true', help='--piece without the forced cut: the target is met by a piece the stepping itself cuts from the web over the blocks (prio/drop deltas only)')
    v.add_argument('--target', action='append', default=[], help='explicit target INDEX:REG|mem (INDEX: position in the trace\'s served list; mem keeps the piece out of registers); repeatable or comma list')
    v.add_argument('--sweep', type=int, default=0, help='one solve per window of the wrong targets, windows at most N passes wide (cut at gaps); --budget each')
    v.add_argument('--sweep-from', type=int, default=0, help='--sweep: skip windows that end before this pass')
    v.add_argument('--sweep-to', type=int, default=0, help='--sweep: skip windows that start after this pass (shards)')
    v.add_argument('--margin', type=int, default=1, help='--lines: passes added on each side of the targets\' passes')
    a = ap.parse_args()
    if a.cmd == 'trace': cmd_trace(a)
    elif a.cmd == 'check': cmd_check(a)
    elif a.cmd == 'walks': cmd_walks(a)
    elif a.cmd == 'solve': cmd_solve(a)
    else: ap.print_help()


if __name__ == '__main__':
    main()
