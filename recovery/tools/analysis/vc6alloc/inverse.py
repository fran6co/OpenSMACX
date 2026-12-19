#!/usr/bin/env python3
"""inverse.py: the allocator run backwards.  Given OUR traced inputs (tracecorpus.py: candidates, per-block
references and n_b, ranges, preferences, the serving order) and the IMAGE's final assignment (the register of each
image web, tied to our traced candidates through fe's aligned rows and truth.match_side), find the smallest input
changes that make the binary-read rules (BACKEND.md 3.2-3.4; README v8) produce the image's registers.

  inverse.py replay TRACE_DIR                         the forward simulator on unchanged inputs (must reproduce the
                                                     traced registers; measures the conflict inference)
  inverse.py solve TRACE_DIR CORPUS [--only 0xA,..] [--json OUT] [--top N]
                                                     per non-exact function: targets, the first decisions that
                                                     disagree, the pairwise priority inequalities they imply, and
                                                     the ranked smallest edit sets (simulator-checked)
  inverse.py temps replay|solve|check ...              the same for regasg's round-robin temporaries (invtemps.py)
  inverse.py check BEFORE_DIR AFTER_DIR SYM           a source change seen both ways: the traced input deltas
                                                     between two traces of one function, and whether the
                                                     simulator fed with them predicts AFTER's registers

Model (all quantities are the tracer's, nothing fitted):
  priority(c) = sum over the blocks of c's weight pass: n_b * f_b * w_c(b) if c is referenced in b (w = summed
      reference costs, 2 an ordinary reference, 1 a constant, 0 a free copy), else -n_b * f_b if c is live through
      b; n_b = number of candidates referenced in b, f_b = 2^depth.  benefit(c) = sum cost * f_b - load penalties.
  serving: per worklist (tracer npass), priority descending, then tie key descending; benefit <= 0 is not served.
  available(c) = base(c) - registers of conflicting candidates already decided.  base and the conflict relation
      are inferred from the trace itself: a register missing from c's traced available set is held by an earlier
      served candidate whose blocks overlap c's (conflict) or, with no such holder, excluded by a fixed-register
      tuple / byte use / frame pointer (base); an earlier candidate whose register stayed available does not
      conflict.  The relation is symmetric, so it also covers pairs the edit serves the other way round.
  pick: lowest score, ties eax ecx edx esi edi ebx ebp; score = sum over undecided conflicting neighbours with
      benefit > 0 of their preference counts for registers still available to them, + 100 * benefit for one with
      a single register left, - own preference counts.

Edits (cost 1 each, k references count k):
  ref+k X@b    k more references of candidate X in block b (X referenced or live there): +2k n_b f_b to X; when X
               was only live through b it becomes referenced there, so n_b + 1 for every candidate of b
  ref-k X@b    k fewer (X keeps at least one reference)
  drop X@b     X no longer referenced in b (live through instead): n_b - 1
  cand+ b      one more candidate referenced in b (a named temporary, a constant used twice, a value kept live):
               n_b + 1, so + f_b w_c for each candidate referenced in b and - f_b for each live through it
  cand- Y@b    = drop Y@b, read from the other side
  span+ X@b    X's range extended through block b (an earlier load, a later last use): -n_b f_b
  key X>Y      X's tie key above Y's (on equal priority only)

The search: the targets of the matched candidates; the score of an input state = (number of matched candidates
in their image register, minus the position of the first disagreement in the serving order); single edits over the
blocks of the candidates involved in the first disagreements (the candidate, the holders of its image register,
the neighbours the image gives the registers it scores better), each with the k its gap needs; then a beam over
pairs and triples.  The edits are additive in priority except for the n_b cross term, so every reported set is
re-evaluated with the block arithmetic recomputed exactly.  It is a screen: a natural source change must still be
found that produces the edit, and `recover measure` decides."""
import sys, os, re, json, pickle, argparse, collections, math
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(H)))
sys.path.insert(0, os.path.dirname(H))
sys.path.insert(0, H)
import truth

ORDER = truth.ORDER
SCR = truth.SCR
RIDX = {r: i for i, r in enumerate(ORDER)}


# ------------------------------------------------------------------------------------------------ the inputs
class Fn:
    def __init__(self, tr):
        self.tr = tr
        S = self.S = tr['served']
        # block states per weight pass q: list of dicts(num, nb, f, R {label: w}, L set, lines)
        self.passes = collections.defaultdict(list)
        for b in tr['blocks']:
            R = {}
            L = set()
            for (l, sg, n, w) in b['upd']:
                if sg == '+':
                    R[l] = w
                else:
                    L.add(l)
            lines = collections.Counter()
            for l, lst in b['refs'].items():
                for x in lst:
                    if len(x) > 3 and x[3] is not None:
                        lines[x[3]] += 1
            ben = collections.defaultdict(int)
            for l, lst in b['refs'].items():
                for x in lst:
                    ben[l] += x[0] * b['factor']
            self.passes[b['npass']].append(dict(num=b['num'], depth=b['depth'], nb=b['nb'], f=b['factor'], R=R, L=L,
                                                lines=lines, ben=dict(ben), extra=b['nb'] - len(R)))
        self._lr = {}
        self.base_prio = self.prio_all({})
        # served -> weight pass q (latest whose computed priority equals the traced one)
        self.q = []
        for s in S:
            qs = [q for q in self.passes if self.base_prio.get((q, s['label'])) == s['prio']]
            self.q.append(max(qs) if qs else None)
        self.byname = collections.defaultdict(list)
        for i, s in enumerate(S):
            self.byname[s['label']].append(i)
        self.infer()

    # priorities of every (pass, label) from block states, with edits applied
    def prio_all(self, E):
        """E: dict with keys ('w', q-indep block num, label) -> delta w, ('nb', num) -> delta nb, ('drop', num, label),
        ('span', num, label), ('unspan', num, label).  -> {(q, label): priority}"""
        P = collections.defaultdict(int)
        for q, bl in self.passes.items():
            for b in bl:
                num = b['num']
                R = b['R']
                L = b['L']
                if E:
                    R = dict(R)
                    L = set(L)
                    for k, v in E.items():
                        if k[1] != num:
                            continue
                        if k[0] == 'w' and (k[2] in R or k[2] in L):
                            if k[2] in L:
                                L.discard(k[2])
                                R[k[2]] = 0
                            R[k[2]] = max(0, R[k[2]] + v)
                        elif k[0] == 'drop' and k[2] in R:
                            del R[k[2]]
                            L.add(k[2])
                        elif k[0] == 'gone':
                            R.pop(k[2], None)
                            L.discard(k[2])
                        elif k[0] == 'span' and k[2] not in R:
                            L.add(k[2])
                nb = len(R) + b['extra'] + (E.get(('nb', num), 0) if E else 0)
                n = nb * b['f']
                for l, w in R.items():
                    P[(q, l)] += n * w
                for l in L:
                    P[(q, l)] -= n
        return P

    def label_range(self, lab, q):
        key = (lab, q)
        if key not in self._lr:
            bl = self.passes.get(q, []) if q is not None else [b for v in self.passes.values() for b in v]
            self._lr[key] = {b['num'] for b in bl if lab in b['R'] or lab in b['L']} - {65535}
        return self._lr[key]

    def ranges(self, i):
        """block numbers of served i in its weight pass"""
        q = self.q[i]
        lab = self.S[i]['label']
        if q is None:
            return set(self.S[i]['mblocks'])
        return {b['num'] for b in self.passes[q] if lab in b['R'] or lab in b['L']}

    def infer(self):
        S = self.S
        n = len(S)
        self.base = [None] * n
        self.conf = collections.defaultdict(set)
        self.nconf = collections.defaultdict(set)
        mb = [(set(s['mblocks']) or self.ranges(i)) - {65535} for i, s in enumerate(S)]
        self.mb = mb
        for i, s in enumerate(S):
            if not s['reg']:
                continue
            A = set(s['avail'])
            fixed = set()
            for r in ORDER:
                if r in A:
                    continue
                H = [j for j in range(i) if S[j]['reg'] == r and mb[j] & mb[i]]
                if H:
                    for j in H:
                        self.conf[i].add(j)
                        self.conf[j].add(i)
                else:
                    fixed.add(r)
            for j in range(i):
                if S[j]['reg'] and S[j]['reg'] in A:
                    self.nconf[i].add(j)
                    self.nconf[j].add(i)
            self.base[i] = set(ORDER) - fixed
        # preferences per label: the neighbour notes (what the pick really counted for it)
        self.pref = collections.defaultdict(dict)
        for s in S:
            for kind, who, r, v in s['nb']:
                if kind == 'pref':
                    self.pref[who][r] = max(v, self.pref[who].get(r, 0))
        # the notes name true neighbours: add them to the conflict relation
        self.lab2i = {}
        for i, s in enumerate(S):
            self.lab2i.setdefault(s['label'], i)
        for i, s in enumerate(S):
            for kind, who, r, v in s['nb']:
                j = self.lab2i.get(who)
                if j is not None and j != i:
                    self.conf[i].add(j)
                    self.conf[j].add(i)
        # an earlier candidate whose register stayed available does not conflict (ranges change at splits)
        for i in range(n):
            self.conf[i] -= self.nconf[i]

    # ---------------------------------------------------------------------------------- forward simulation
    def simulate(self, dprio=None, dkey=None, dben=None, trace=False, dpass=None, gone=(), newc=()):
        if newc:
            return self._with_new(newc, lambda: self.simulate(dprio, dkey, dben, trace, dpass, gone))
        S = self.S
        dprio = dprio or {}
        dkey = dkey or {}
        dben = dben or {}
        dpass = dpass or {}
        reg = {}
        decided = set()
        order_all = []
        groups = collections.defaultdict(list)
        for i, s in enumerate(S):
            groups[dpass.get(i, s['npass'])].append(i)
        notes = []
        for np_, idx in sorted(groups.items()):
            def k(i):
                s = S[i]
                return (-(s['prio'] + dprio.get(i, 0)), -(s['key'] + dkey.get(i, 0)), i)
            idx = sorted(idx, key=k)
            for i in idx:
                s = S[i]
                order_all.append(i)
                if i in decided:
                    continue
                if i in gone:
                    decided.add(i)
                    reg[i] = 'temp'
                    continue
                if not s['reg']:
                    decided.add(i)
                    if s['benefit'] + dben.get(i, 0) > 0 and s['out'] == 'skip':
                        notes.append(('positive', i))
                    continue
                decided.add(i)
                if s['benefit'] + dben.get(i, 0) <= 0 and s['benefit'] > 0:
                    # (served with benefit <= 0 in the trace: the one-block exception, BACKEND 3.1)
                    reg[i] = None
                    continue
                held = {reg[j] for j in self.conf[i] if j in decided and reg.get(j)}
                av = [r for r in ORDER if r in self.base[i] and r not in held]
                if not av:
                    reg[i] = None
                    continue
                sc = collections.Counter()
                for j in self.conf[i]:
                    if j in decided or S[j]['benefit'] + dben.get(j, 0) <= 0:
                        continue
                    if self.base[j] is None:
                        continue
                    hj = {reg[x] for x in self.conf[j] if x in decided and reg.get(x)}
                    avj = [r for r in ORDER if r in self.base[j] and r not in hj]
                    for r, v in self.pref.get(S[j]['label'], {}).items():
                        if r in avj:
                            sc[r] += v
                    if len(avj) == 1:
                        sc[avj[0]] += 100 * (S[j]['benefit'] + dben.get(j, 0))
                # neighbours never given a register in the trace: their notes as recorded, unless a candidate
                # decided before this one only in the simulation (not in the trace) takes that register inside
                # the neighbour's range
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
                best = None
                for r in av:
                    if best is None or sc[r] < sc[best]:
                        best = r
                reg[i] = best
        if trace:
            return reg, order_all, notes
        return reg

    def new_cand(self, num, w=4):
        """a synthetic candidate referenced only in block num (a named local with one definition and one use, a
        value kept in a register: BACKEND 3.1, README v8 round 5): priority (n_b + 1) f_b w with the block's n_b
        counted after the edit's own +1, benefit w f_b, conflicting with every served candidate whose blocks
        include num, base = the most common base set among them, served in their most common worklist"""
        b = self.block_info(num)
        if b is None:
            return None
        nb = b['nb'] + 1
        conf = [j for j in range(len(self.S)) if num in self.mb[j] and self.base[j] is not None]
        bases = collections.Counter(frozenset(self.base[j]) for j in conf)
        npass = collections.Counter(self.S[j]['npass'] for j in conf if self.q[j] is not None)
        return dict(label='new@%d' % num, prio=nb * b['f'] * w, key=0, benefit=w * b['f'], npass=(npass.most_common(1)[0][0] if npass else 0),
                    conf=set(conf), base=set(bases.most_common(1)[0][0]) if bases else set(ORDER) - {'ebp'}, num=num)

    def _with_new(self, newc, fn):
        """run fn with the synthetic candidates appended to S (their own register and its occupancy)"""
        S0, base0, conf0, mb0, q0 = self.S, self.base, self.conf, self.mb, self.q
        try:
            S = list(S0); base = list(base0); mb = list(mb0); q = list(q0)
            conf = collections.defaultdict(set, {k: set(v) for k, v in conf0.items()})
            for c in newc:
                i = len(S)
                S.append(dict(label=c['label'], prio=c['prio'], key=c['key'], benefit=c['benefit'], npass=c['npass'], reg='new',
                              out='', nb=[], own={}, avail=sorted(c['base']), split=False, mblocks=[c['num']], kind='new'))
                base.append(set(c['base'])); mb.append({c['num']}); q.append(None)
                for j in c['conf']:
                    conf[i].add(j); conf[j].add(i)
            self.S, self.base, self.conf, self.mb, self.q = S, base, conf, mb, q
            return fn()
        finally:
            self.S, self.base, self.conf, self.mb, self.q = S0, base0, conf0, mb0, q0

    # ---------------------------------------------------------------------------------- edits -> deltas
    def deltas(self, E, keys=None):
        """E (block edits, see prio_all) -> dprio {served i: delta}, dben"""
        P = self.prio_all(E)
        dprio = {}
        for i, s in enumerate(self.S):
            q = self.q[i]
            if q is None:
                continue
            d = P.get((q, s['label']), 0) - self.base_prio.get((q, s['label']), 0)
            if d:
                dprio[i] = d
        dben = {}
        for k, v in E.items():
            if k[0] == 'w':
                f = self.blockf(k[1])
                for i in self.byname.get(k[2], ()):
                    dben[i] = dben.get(i, 0) + v * f
        return dprio, dben

    def blockf(self, num):
        for bl in self.passes.values():
            for b in bl:
                if b['num'] == num:
                    return b['f']
        return 1

    def block_info(self, num):
        for q in sorted(self.passes):
            for b in self.passes[q]:
                if b['num'] == num:
                    return b
        return None


# --------------------------------------------------------------------------------------------- the targets
R32 = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx',
       'cx': 'ecx', 'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi'}
_REGRX = re.compile(r'\b(e[abcd]x|e[sd]i|ebp|[abcd][lhx]|[sd]i)\b')


def _shape(t):
    """an instruction with its registers and numbers blanked: two aligned rows of the same shape pair operands"""
    return re.sub(r'\b(0x[0-9a-f]+|\d+)\b', 'N', _REGRX.sub('R', t))


def _own_lines(tr, i):
    """the source lines (trace-relative) of piece i's own references: its blocks' records at its weight pass.

    The weight pass is the latest logged weight table at or before its worklist that carries the label (as
    passmodel.PFn.zero_ok): a weight table is not logged for every worklist, and most pieces are served in a later
    worklist than their records (order_veh 0x5947C0 at 7a7ef96ee: 574 of 646 served pieces; tmp1d24#33, worklist 20,
    has its b24-b127 records only at pass 19). Reading the worklist's own pass alone left those pieces without own
    lines, so their vote fell back to every match_side web of the register: #33 took ebx from webs at L426/L1266
    (other code) while the image holds it in esi over 0x5949c3-0x594fbb."""
    s = tr['served'][i]
    mb = set(s['mblocks'] or ())
    lab = s['label']
    byq = collections.defaultdict(set)
    for b in tr.get('blocks', ()):
        q = int(b['npass'])
        if q > int(s['npass']) or int(b['num']) not in mb or lab not in b['refs']:
            continue
        for x in b['refs'][lab]:
            if len(x) > 3 and x[3] is not None:
                byq[q].add(x[3])
    return byq[max(byq)] if byq else set()


def targets(f, tr):
    """served index -> image register (majority of its matched webs).

    BACKEND 100.13: a listing web whose references are not all in equal rows votes for a piece only if one of them sits on a source line of the
    piece's own references (its blocks at its weight pass); match_side's line pairing alone also binds webs of other
    code on a shared line (inline expansions, macro-wide lines). Each kept web votes per aligned row: the image
    register in the same operand position of the paired instruction (same shape: registers and numbers blanked),
    when one register has a majority of those rows; otherwise the image web paired by truthleads.match_webs. Pieces
    with no own-line record (no block reference with a line at their weight pass) keep the earlier rule.
    Own lines come from the latest weight pass at or before the piece's worklist (see _own_lines). A web off its
    bound piece's own lines is rebound to the piece of its register whose own lines it shares most (one best; no
    vote on a tie) and votes there by rows, with its references on those lines only: match_side's whole-range line
    overlap binds a long listing web to the piece with the smallest line set (order_veh 0x5947C0: the vehidx web
    0x1fb-0x63f, L108-L925, went to _faction#282, own lines L646-L711, instead of tmp1d24#33, own lines L108-L439;
    rebound, #33 gets esi, the image's 0x5949c3-0x594fbb register). An equal-row web off the piece's own lines
    votes only for a piece with no other vote (order_veh: tmp1d24#33 got ebx from `mov ebx,[ebp-0x40]; add eax,ebx`
    at L1266). order_veh: 20 targets change; 19 now name the image register of the rows on the piece's own lines,
    one wrong target (_veh_id#133 ecx, image esi) is withdrawn; agreement with those rows 447 -> 466 of 468 -> 478.
    INVERSE_TARGETS_OLD=1 restores the earlier rule (all match_side webs, web-pair votes) for comparison."""
    import binmodel
    import truthleads
    Xo = binmodel.extract(f, 'ours')
    Xi = binmodel.extract(f, 'image')
    if Xo is None or Xi is None:
        return None
    old = os.environ.get('INVERSE_TARGETS_OLD') == '1'
    m, st = truth.match_side(Xo, tr)
    o2i = truthleads.match_webs(Xo, Xi, f['rows'])
    votes = collections.defaultdict(collections.Counter)
    weak = collections.defaultdict(collections.Counter)
    tcls = collections.defaultdict(collections.Counter)
    # an instruction in an equal fe row names the same registers on both sides: a web whose references all sit in
    # equal rows is in our register in the image too, whatever image web the reference vote picked
    # (also a row whose two instructions name the same registers in another operand order: [ecx+edx] / [edx+ecx])
    regtok = lambda t: sorted(re.findall(r'\b(e[abcd]x|e[sd]i|ebp|[abcd][lh])\b', t))
    eq = {c[0] for flag, o, c in f['rows'] if c is not None and o is not None and (flag == '  ' or (
        o[1].split(' ')[0] == c[1].split(' ')[0] and regtok(o[1]) == regtok(c[1])))}
    pair = {c[0]: o[1] for flag, o, c in f['rows'] if c is not None and o is not None}
    d = tr.get('_lineoff')
    own = {}
    S = tr['served']

    def ownl(i):
        if i not in own:
            own[i] = _own_lines(tr, i)
        return own[i]

    def rowvote(w, refs):
        rv = collections.Counter()
        for j in refs:
            ot = Xo['code'].ins[j][1]
            it = pair.get(Xo['code'].ins[j][0])
            if it is None or _shape(it) != _shape(ot):
                continue
            to = [R32.get(x, x) for x in _REGRX.findall(ot)]
            ti = [R32.get(x, x) for x in _REGRX.findall(it)]
            if len(to) != len(ti):
                continue
            for a, b in zip(to, ti):
                if a == w['reg']:
                    rv[b] += 1
        return rv

    byreg = collections.defaultdict(list)
    for j, s in enumerate(S):
        if s['reg']:
            byreg[s['reg']].append(j)
    for k, i in m.items():
        w = Xo['webs'][k]
        wl = {Xo['code'].lines[j] - d for j in w['refs'] if j in Xo['code'].lines} if d is not None else set()
        if all(Xo['code'].ins[j][0] in eq for j in w['refs']):
            # off the piece's own lines an equal-row web is other code too: its vote counts only for a piece that
            # gets no other vote
            off = not old and d is not None and wl and ownl(i) and not (wl & own[i])
            (weak if off else votes)[i][w['reg']] += len(w['refs'])
            continue
        rebound = False
        if not old and d is not None and wl and ownl(i) and not (wl & own[i]):
            # a web voting through differing rows off the piece's own lines is other code: it goes to the piece of
            # its register whose own lines it shares most (one best), voting with its references on those lines only
            best = collections.Counter({j: len(wl & ownl(j)) for j in byreg.get(w['reg'], ()) if j != i})
            top = best.most_common(2)
            if not top or not top[0][1] or (len(top) > 1 and top[1][1] == top[0][1]):
                continue
            i = top[0][0]
            rebound = True
        refs = [j for j in w['refs'] if not rebound or Xo['code'].lines.get(j, -1) - d in own[i]]
        if all(Xo['code'].ins[j][0] in eq for j in refs):
            votes[i][w['reg']] += len(refs)
            continue
        known = rebound or bool(not old and d is not None and wl and ownl(i))
        if known:   # without the piece's own lines, the earlier web-pair vote stays (fallback)
            rv = rowvote(w, refs)
            if rv and rv.most_common(1)[0][1] * 2 > sum(rv.values()):
                votes[i][rv.most_common(1)[0][0]] += rv.most_common(1)[0][1]   # one vote per paired row
                q = o2i.get(k)
                if q is not None:
                    tcls[i][Xi['webs'][q]['cls']] += 1
                continue
            if rebound:
                continue
        q = o2i.get(k)
        if q is not None:
            votes[i][Xi['webs'][q]['reg']] += len(w['refs'])
            tcls[i][Xi['webs'][q]['cls']] += 1
    for i, c in weak.items():
        if not votes.get(i):
            votes[i] = c
    out = {i: c.most_common(1)[0][0] for i, c in votes.items() if c and tr['served'][i]['reg']}
    # image webs shaped like a regasg temporary (listing class T): candidates of ours the image may not have
    temps = {i for i in out if tcls[i] and tcls[i].most_common(1)[0][0] == 'T'}
    return out, temps


# ------------------------------------------------------------------------------------------------ the search
def evaluate(F, tgt, reg, order):
    ok = lambda i: reg.get(i) == tgt[i] or reg.get(i) == 'temp'
    agree = sum(1 for i in tgt if ok(i))
    first = next((p for p, i in enumerate(order) if i in tgt and not ok(i)), len(order))
    return agree, first


def describe(F, e):
    kind = e[0]
    b = F.block_info(e[1]) if len(e) > 1 else None
    where = ''
    if b is not None:
        ls = sorted(b['lines'])
        where = ' (block %d depth %d n_b %d%s)' % (b['num'], b['depth'], b['nb'], (' lines %d-%d' % (ls[0], ls[-1])) if ls else '')
    nm = lambda l: l.split('#')[0]
    if kind == 'w':
        return '%s %+d reference%s%s' % (nm(e[2]), e[3] // 2, '' if abs(e[3]) == 2 else 's', where)
    if kind == 'nb':
        return '%+d candidate referenced%s' % (e[2], where)
    if kind == 'new':
        return 'a new candidate (named local, def + use) in the block, with its own register%s' % where
    if kind == 'drop':
        return '%s not referenced%s' % (nm(e[2]), where)
    if kind == 'span':
        return '%s live through%s' % (nm(e[2]), where)
    if kind == 'spanr':
        b2 = F.block_info(e[3])
        ls = sorted(set(b['lines']) | set(b2['lines'])) if b and b2 else []
        return '%s live from block %d to block %d (range extended through them%s)' % (
            nm(e[2]), e[1], e[3], (', lines %d-%d' % (ls[0], ls[-1])) if ls else '')
    if kind == 'untemp':
        return '%s not a candidate (an anonymous temporary: its register then comes from the round robin)' % nm(F.S[e[1]]['label'])
    if kind == 'defer':
        sp = next((s for s in F.S if s['npass'] == F.S[e[1]]['npass'] and s['split']), None)
        return '%s decided only after the split at %s (a candidate of the next worklist: its range or its candidacy formed later)' % (
            nm(F.S[e[1]]['label']), nm(sp['label']) if sp else '?')
    if kind == 'key':
        return 'tie key: %s above %s' % (nm(F.S[e[1]]['label']), nm(F.S[e[2]]['label']))
    return repr(e)


def edit_cost(e):
    if e[0] == 'w':
        return abs(e[3]) // 2
    if e[0] == 'nb':
        return abs(e[2])
    return 1


def apply_edits(F, edits):
    E = {}
    keys = {}
    dpass = {}
    gone = set()
    newc = []
    for e in edits:
        if e[0] == 'w':
            E[('w', e[1], e[2])] = E.get(('w', e[1], e[2]), 0) + e[3]
        elif e[0] == 'nb':
            E[('nb', e[1])] = E.get(('nb', e[1]), 0) + e[2]
        elif e[0] == 'new':
            E[('nb', e[1])] = E.get(('nb', e[1]), 0) + 1
            c = F.new_cand(e[1])
            if c is not None:
                newc.append(c)
        elif e[0] in ('drop', 'span'):
            E[(e[0], e[1], e[2])] = 1
        elif e[0] == 'spanr':
            on = False
            q = next((q for q, bl in F.passes.items() if any(b['num'] == e[1] for b in bl) and any(b['num'] == e[3] for b in bl)), None)
            for b in F.passes.get(q, []):
                if b['num'] == e[1]:
                    on = True
                if on:
                    E[('span', b['num'], e[2])] = 1
                if b['num'] == e[3]:
                    break
        elif e[0] == 'key':
            keys[e[1]] = F.S[e[2]]['key'] - F.S[e[1]]['key'] + 1
        elif e[0] == 'defer':
            dpass[e[1]] = e[2]
        elif e[0] == 'untemp':
            gone.add(e[1])
            lab = F.S[e[1]]['label']
            for bl in F.passes.values():
                for b in bl:
                    if lab in b['R']:
                        E[('gone', b['num'], lab)] = 1
    dprio, dben = F.deltas(E)
    return dprio, keys, dben, dpass, gone, newc


def involved(F, tgt, reg, order, nfirst=3):
    """the first disagreeing candidates and, for each, the candidates whose order decides it"""
    S = F.S
    dis = [i for i in order if i in tgt and reg.get(i) != tgt[i]][:nfirst]
    inv = set(dis)
    pairs = []
    pos = {i: p for p, i in enumerate(order)}
    for i in dis:
        R = tgt[i]
        # holders of the image register among conflicting candidates served before it
        for j in F.conf[i]:
            if reg.get(j) == R and pos.get(j, 1 << 30) < pos[i]:
                inv.add(j)
                pairs.append((i, j, 'above', 'holds %s' % R))
        # registers the pick prefers to the image's: someone the image gives them must come first
        for r in ORDER:
            if r == R:
                break
            if r not in F.base[i]:
                continue
            for j in F.conf[i]:
                if tgt.get(j) == r and pos.get(j, 1 << 30) > pos[i]:
                    inv.add(j)
                    pairs.append((j, i, 'above', 'image gives it %s' % r))
        # the image register scores high through an undecided neighbour's preference or last register: the
        # candidate that takes that register from the neighbour must be decided first
        for kind, who, r, v in S[i]['nb']:
            if r != R:
                continue
            n = F.lab2i.get(who)
            if n is not None and F.base[n] is not None:
                inv.add(n)
                cn = F.conf[n]
            else:
                rn = F.label_range(who, F.q[i])
                cn = [j for j in range(len(S)) if F.mb[j] & rn]
            for j in cn:
                if j != i and reg.get(j) == R and pos.get(j, 1 << 30) > pos[i]:
                    inv.add(j)
                    pairs.append((j, i, 'above', 'takes %s from %s (%s %+d)' % (R, who, kind, v)))
        # our register: the image gives it to a conflicting candidate served later
        for j in F.conf[i]:
            if tgt.get(j) == reg.get(i) and pos.get(j, 1 << 30) > pos[i]:
                inv.add(j)
                pairs.append((j, i, 'above', 'image gives it %s' % reg.get(i)))
    return dis, inv, pairs


def catalogue(F, inv, gaps, temps=(), tgt_regs=None):
    tgt_regs = tgt_regs or {}
    """single edits on the blocks of the involved candidates"""
    S = F.S
    E = set()
    for i in inv:
        q = F.q[i]
        if q is None:
            continue
        lab = S[i]['label']
        for b in F.passes[q]:
            n = (b['nb']) * b['f']
            if lab in b['R'] or lab in b['L']:
                unit = max(1, 2 * n)
                for g in gaps.get(i, [1]):
                    k = max(1, min(8, int(math.ceil((abs(g) + 1) / float(unit)))))
                    E.add(('w', b['num'], lab, 2 * k))
                if lab in b['R']:
                    E.add(('w', b['num'], lab, 2))
                    E.add(('w', b['num'], lab, 4))
                    if b['R'][lab] >= 4:
                        E.add(('w', b['num'], lab, -2))
                    E.add(('drop', b['num'], lab))
                E.add(('nb', b['num'], 1))
                E.add(('new', b['num']))
                E.add(('nb', b['num'], -1))
                E.add(('nb', b['num'], 2))
        # the range extended: one block further each side, or hoisted to / sunk to any block of the pass
        # (a load moved to the entry, a value kept to the end): one edit for the whole stretch
        nums = [b['num'] for b in F.passes[q]]
        rng = [k for k, b in enumerate(F.passes[q]) if lab in b['R'] or lab in b['L']]
        if rng:
            lo, hi = min(rng), max(rng)
            for k in (lo - 1, hi + 1):
                if 0 <= k < len(nums):
                    E.add(('span', nums[k], lab))
            for k in range(0, lo - 1):
                E.add(('spanr', nums[k], lab, nums[lo - 1]))
            for k in range(hi + 2, len(nums)):
                E.add(('spanr', nums[hi + 1], lab, nums[k]))
    for i in inv:
        # a scratch-register candidate the image may hold as a regasg temporary instead (its register then comes
        # from the round robin, not from the pick): one class change
        if i in temps or (S[i]['reg'] in SCR and tgt_regs.get(i) in SCR and S[i]['kind'] in ('var', 'local', 'tmp')):
            E.add(('untemp', i))
    npasses = sorted({s['npass'] for s in S})
    for i in inv:
        if S[i]['reg'] and S[i]['npass'] != npasses[-1]:
            nxt = npasses[npasses.index(S[i]['npass']) + 1]
            E.add(('defer', i, nxt))
    for i in inv:
        for j in inv:
            if i != j and S[i]['prio'] == S[j]['prio'] and S[i]['key'] < S[j]['key']:
                E.add(('key', i, j))
    return E


def solve(F, tgt, top=8, beam=24, maxk=3, temps=(), budget=40.0):
    reg0, order0, _ = F.simulate(trace=True)
    base = evaluate(F, tgt, reg0, order0)
    dis, inv, pairs = involved(F, tgt, reg0, order0)
    S = F.S
    gaps = collections.defaultdict(list)
    for a, b, rel, why in pairs:
        g = (S[b]['prio'] - S[a]['prio'])
        gaps[a].append(g)
        gaps[b].append(g)
    cat = sorted(catalogue(F, inv, gaps, temps, tgt), key=repr)
    seen = {}
    good0 = {i for i, r in tgt.items() if reg0.get(i) == r}
    first_i = dis[0] if dis else None

    def score(edits):
        key = tuple(sorted(edits, key=repr))
        if key in seen:
            return seen[key]
        dp, dk, db, dps, gone, newc = apply_edits(F, edits)
        reg, order, notes = F.simulate(dp, dk, db, trace=True, dpass=dps, gone=gone, newc=newc)
        order = [i for i in order if i < len(S)]
        ag, first = evaluate(F, tgt, reg, order)
        good = {i for i, r in tgt.items() if reg.get(i) == r or reg.get(i) == 'temp'}
        cost = sum(edit_cost(e) for e in edits)
        lost = sorted(good0 - good)
        # a loss onto a register the trace had unavailable to it: the edit moved the holder, but the register
        # may also have been excluded by a fixed-register tuple (the trace cannot tell the two apart)
        unc = [i for i in lost if reg.get(i) and reg.get(i) != 'temp' and reg.get(i) not in S[i]['avail']]
        r = dict(agree=ag + len(unc), first=first, cost=cost, gained=sorted(good - good0),
                 lost=[i for i in lost if i not in unc], unc=unc, fixes_first=first_i in good, edits=list(key))
        seen[key] = r
        return r
    bkey = lambda r: (-r['agree'], -r['fixes_first'], -r['first'], r['cost'])
    import time
    t0 = time.time()
    singles = []
    for e in cat:
        singles.append(score([e]))
        if time.time() - t0 > budget / 2:
            break
    singles.sort(key=bkey)
    frontier = [r['edits'] for r in singles[:beam]]
    pool = [r['edits'][0] for r in singles[:beam * 2]]
    for depth in range(2, maxk + 1):
        nxt = []
        for es in frontier:
            if time.time() - t0 > budget:
                break
            for e in pool:
                if e not in es:
                    nxt.append(score(es + [e]))
        nxt.sort(key=bkey)
        frontier = [r['edits'] for r in nxt[:beam]]
    allr = [r for r in seen.values() if r['gained']]

    def pick(rs, key, n):
        out = []
        for r in sorted(rs, key=key):
            if any(set(o['edits']) <= set(r['edits']) and o['agree'] >= r['agree'] and len(o['lost']) <= len(r['lost']) for o in out):
                continue
            out.append(r)
            if len(out) >= n:
                break
        return out
    # ranked by agreement, then cost; and, separately, the cheapest sets that fix the first disagreement
    ncls = lambda r: sum(1 for e in r['edits'] if e[0] == 'untemp')
    best = pick([r for r in allr if r['agree'] > base[0]], lambda r: (-r['agree'], ncls(r), r['cost'], -r['first']), top)
    firstfix = pick([r for r in allr if r['fixes_first']], lambda r: (len(r['lost']), ncls(r), r['cost'], -r['agree']), max(3, top // 2))
    return dict(base=base, dis=dis, pairs=pairs, solutions=best, firstfix=firstfix, ntargets=len(tgt), ncat=len(cat))


# ---------------------------------------------------------------------------------------------- commands
def cmd_replay(a):
    T = truth.load_trace(a.trace)
    c = collections.Counter()
    bad = []
    for (unit, sym), f in T.items():
        if not f['served']:
            continue
        F = Fn(f)
        reg = F.simulate()
        ok = True
        for i, s in enumerate(f['served']):
            if s['reg']:
                c['served'] += 1
                c['same'] += reg.get(i) == s['reg']
                ok &= reg.get(i) == s['reg']
            c['q_found'] += F.q[i] is not None
            c['cand'] += 1
        c['fn'] += 1
        c['fn_ok'] += ok
        if not ok and len(bad) < a.show:
            bad.append((unit, sym))
    print('replay on unchanged inputs: registers %s, functions %s; weight pass found for %s of the serving rows' % (
        truth.pct(c['same'], c['served']), truth.pct(c['fn_ok'], c['fn']), truth.pct(c['q_found'], c['cand'])))
    for b in bad:
        print('  differs:', *b)


def fmt_solution(F, r, base, ntg):
    nm = lambda i: F.S[i]['label']
    return '%d/%d (%+d)  cost %d: %s%s%s' % (
        r['agree'], ntg, r['agree'] - base[0], r['cost'], '; '.join(describe(F, e) for e in r['edits']),
        ('  | gains ' + ' '.join(nm(i) for i in r['gained'][:6])) if r['gained'] else '',
        ('  | loses ' + ' '.join(nm(i) for i in r['lost'][:6])) if r['lost'] else '') + (
        ('  | (moves %s onto a register the trace had unavailable: counted as kept)' % ' '.join(nm(i) for i in r['unc'][:4])) if r['unc'] else '')


def report(F, tgt, res, head):
    S = F.S
    out = [head]
    reg0 = F.simulate()
    out.append('  targets %d matched candidates, %d already in the image register; catalogue %d single edits' % (
        res['ntargets'], res['base'][0], res['ncat']))
    for i in res['dis']:
        s = S[i]
        out.append('  DISAGREE %-24s ours %-4s image %-4s priority %d key %d benefit %d available %s lines %s' % (
            s['label'], reg0.get(i), tgt[i], s['prio'], s['key'], s['benefit'], ' '.join(s['avail']),
            ' '.join(map(str, sorted({l for l, _ in s.get('lines', [])})[:6]))))
    seenp = set()
    for a_, b_, rel, why in res['pairs']:
        if (a_, b_) in seenp:
            continue
        seenp.add((a_, b_))
        g = S[b_]['prio'] - S[a_]['prio']
        out.append('  NEED     %s above %s (%s): gap %d%s' % (
            S[a_]['label'], S[b_]['label'], why, g + (0 if S[a_]['key'] > S[b_]['key'] else 1) if g >= 0 else g,
            '' if g >= 0 else ' (already above in priority: availability or score decides)'))
    for r in res['solutions']:
        out.append('  EDIT     ' + fmt_solution(F, r, res['base'], res['ntargets']))
    for r in res['firstfix']:
        if r not in res['solutions']:
            out.append('  FIRST    ' + fmt_solution(F, r, res['base'], res['ntargets']))
    return '\n'.join(out)


def solve_one(job):
    unit, addr, f, tr, top = job
    try:
        F = Fn(tr)
        tt = targets(f, tr)
        tgt, temps = tt if tt else (None, set())
    except Exception as e:
        return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='error', text=repr(e))
    if not tgt:
        return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='notarget', text='')
    reg0, order0, _ = F.simulate(trace=True)
    # candidates the replay already gets wrong on unchanged inputs are the simulator's error, not the image's: no
    # target for them
    bad = [i for i in tgt if reg0.get(i) != F.S[i]['reg']]
    for i in bad:
        del tgt[i]
    ag, first = evaluate(F, tgt, reg0, order0)
    if ag == len(tgt):
        return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls='agree', text='', ntargets=len(tgt))
    res = solve(F, tgt, top=top, temps=temps)
    S_ = F.S
    head = '%08X %s %s rows %s' % (addr, unit, f['sym'][:70], f['diff'])
    txt = report(F, tgt, res, head)
    sols = res['solutions']
    full = [r for r in sols if r['agree'] == len(tgt)]
    cls = 'full' if full else ('partial' if sols else ('firstfix' if res['firstfix'] else 'nosolution'))
    best = (full or sols or res['firstfix'] or [None])[0]
    js = lambda r: dict(agree=r['agree'], cost=r['cost'], first=r['first'], edits=[describe(F, e) for e in r['edits']],
                        raw=[list(map(str, e)) for e in r['edits']], gained=[F.S[i]['label'] for i in r['gained']],
                        lost=[F.S[i]['label'] for i in r['lost']], kinds=sorted({e[0] for e in r['edits']}))
    return dict(addr=addr, unit=unit, sym=f['sym'], diff=f['diff'], cls=cls, text=txt, ntargets=len(tgt),
                agree=ag, best_cost=best['cost'] if best else None, best_agree=best['agree'] if best else None,
                best=[describe(F, e) for e in best['edits']] if best else None,
                best_kinds=sorted({e[0] for e in best['edits']}) if best else None,
                need=[dict(above=S_[a_]['label'], below=S_[b_]['label'], why=w, gap=S_[b_]['prio'] - S_[a_]['prio']) for a_, b_, _, w in res['pairs']],
                solutions=[js(r) for r in sols], firstfix=[js(r) for r in res['firstfix']])


def cmd_solve(a):
    from multiprocessing import Pool
    T = truth.load_trace(a.trace)
    bysym = collections.defaultdict(list)
    for (unit, sym), f in T.items():
        bysym[sym].append(f)
    only = {int(x, 16) for x in a.only.split(',') if x}
    jobs = []
    for unit, addr, f in truth.corpus_iter(a.corpus, False):
        if only and addr not in only:
            continue
        tr = T.get((unit, f['sym'])) or (bysym.get(f['sym']) or [None])[0]
        if tr is None or not tr['served']:
            continue
        jobs.append((unit, addr, f, tr, a.top))
    results = []
    with Pool(a.jobs) as pool:
        for r in pool.imap_unordered(solve_one, jobs):
            results.append(r)
            print('%d/%d %08X %s' % (len(results), len(jobs), r['addr'], r['cls']), file=sys.stderr, flush=True)
            if a.verbose and r['text']:
                print(r['text'], flush=True)
    rank = lambda r: (dict(full=0, partial=1, firstfix=2).get(r['cls'], 3), r.get('best_cost') or 99, r['diff'] if isinstance(r['diff'], int) else 1 << 20)
    results.sort(key=rank)
    cnt = collections.Counter(r['cls'] for r in results)
    lines = ['non-exact traced functions: %d; %s' % (len(results), ', '.join('%s %d' % kv for kv in sorted(cnt.items())))]
    for r in results:
        if r['text']:
            lines.append('')
            lines.append('[%s] ' % r['cls'].upper() + r['text'])
    txt = '\n'.join(lines)
    if a.out:
        open(a.out, 'w').write(txt + '\n')
    else:
        print(txt)
    if a.json:
        json.dump(results, open(a.json, 'w'), indent=1, default=str)
    print(lines[0], file=sys.stderr)


def align(SA, SB):
    """served candidates of two traces of one function: same name class and reference lines (with the best global
    line shift, and a per-candidate shift of up to 3 lines), then any unmatched pair whose lines overlap"""
    def cls(s):
        return truth.cand_key(s)[0]

    def L(s):
        return sorted({l for l, _ in s.get('lines', [])})
    m = {}
    used = set()
    for tol in (0, 1, 2, 3):
        for i, s in enumerate(SA):
            if i in m:
                continue
            la = L(s)
            best = None
            for j, t in enumerate(SB):
                if j in used or cls(t) != cls(s) or bool(t['reg']) != bool(s['reg']):
                    continue
                lb = L(t)
                if len(la) != len(lb):
                    continue
                if la and lb:
                    ds = {b - a for a, b in zip(la, lb)}
                    if len(ds) != 1 or abs(next(iter(ds))) > tol:
                        continue
                elif la or lb:
                    continue
                if s['prio'] == t['prio'] and best is None or best is None:
                    best = j
            if best is not None:
                m[i] = best
                used.add(best)
    for i, s in enumerate(SA):
        if i in m or not s['reg']:
            continue
        la = set(L(s))
        best = None
        for j, t in enumerate(SB):
            if j in used or not t['reg']:
                continue
            ov = len(la & set(L(t))) + len(la & {x - 1 for x in L(t)})
            if ov and (best is None or ov > best[0]):
                best = (ov, j)
        if best:
            m[i] = best[1]
            used.add(best[1])
    return m


def cmd_check(a):
    """two traces of one function: the input deltas a source change made, and the simulator's prediction"""
    A = pickle.load(open(a.before, 'rb'))
    B = pickle.load(open(a.after, 'rb'))
    sym = next(k for k in A if a.sym in k)
    FA, FB = Fn(A[sym]), Fn(B[sym])
    m = align(FA.S, FB.S)
    dprio = {}
    dkey = {}
    dben = {}
    for i, j in m.items():
        sa, sb = FA.S[i], FB.S[j]
        if sb['prio'] != sa['prio']:
            dprio[i] = sb['prio'] - sa['prio']
        if sb['benefit'] != sa['benefit']:
            dben[i] = sb['benefit'] - sa['benefit']
    tgt = {i: FB.S[j]['reg'] for i, j in m.items() if FA.S[i]['reg'] and FB.S[j]['reg']}
    # worklist moves: B's worklist of the candidate, mapped onto A's numbering through the aligned candidates
    pmap = {}
    for i, j in m.items():
        pmap.setdefault(FB.S[j]['npass'], collections.Counter())[FA.S[i]['npass']] += 1
    pm = {pb: c.most_common(1)[0][0] for pb, c in pmap.items()}
    dpass = {i: pm[FB.S[j]['npass']] for i, j in m.items() if pm[FB.S[j]['npass']] != FA.S[i]['npass']}
    if dpass:
        print('  worklist moves: %s' % ', '.join('%s %d->%d' % (FA.S[i]['label'], FA.S[i]['npass'], p) for i, p in dpass.items()))
    reg0 = FA.simulate()
    reg1 = FA.simulate(dprio, dkey, dben, dpass=dpass)
    print('%s: %d candidates aligned of %d / %d' % (sym, len(m), len(FA.S), len(FB.S)))
    print('  priority deltas: %s' % ', '.join('%s %+d' % (FA.S[i]['label'], d) for i, d in sorted(dprio.items(), key=lambda kv: -abs(kv[1]))[:12]))
    ch = [i for i in tgt if FA.S[i]['reg'] != tgt[i]]
    print('  registers that change A -> B: %s' % ', '.join('%s %s->%s' % (FA.S[i]['label'], FA.S[i]['reg'], tgt[i]) for i in ch))
    good = sum(1 for i in tgt if reg1.get(i) == tgt[i])
    print('  simulator with the traced deltas predicts %d / %d of B\'s registers (unchanged inputs: %d)' % (
        good, len(tgt), sum(1 for i in tgt if reg0.get(i) == tgt[i])))
    for i in ch:
        print('    %s predicted %s, B %s' % (FA.S[i]['label'], reg1.get(i), tgt[i]))
    if a.solve:
        res = solve(FA, tgt, top=8)
        print(report(FA, tgt, res, '  inverse on A with B\'s registers as targets:'))


def main():
    if len(sys.argv) > 1 and sys.argv[1] == 'temps':
        import invtemps
        return invtemps.main(sys.argv[2:])
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd')
    r = sub.add_parser('replay')
    r.add_argument('trace')
    r.add_argument('--show', type=int, default=10)
    s = sub.add_parser('solve')
    s.add_argument('trace')
    s.add_argument('corpus')
    s.add_argument('--only', default='')
    s.add_argument('--json')
    s.add_argument('--out')
    s.add_argument('--top', type=int, default=6)
    s.add_argument('-v', '--verbose', action='store_true')
    s.add_argument('--jobs', type=int, default=8, help='worker processes (CPU only, no compiler)')
    c = sub.add_parser('check')
    c.add_argument('before')
    c.add_argument('after')
    c.add_argument('sym')
    c.add_argument('--solve', action='store_true')
    a = ap.parse_args()
    dict(replay=cmd_replay, solve=cmd_solve, check=cmd_check)[a.cmd](a)


if __name__ == '__main__':
    main()
