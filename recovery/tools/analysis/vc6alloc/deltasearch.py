#!/usr/bin/env python3
"""deltasearch.py: the inverse of passmodel's replay (w4 r86; README "deltasearch.py").

Given one function's trace (tracecorpus.py) and target registers for its served pieces, search the smallest set of
per-piece deltas that makes passmodel's whole-function replay (PFn.simulate) give every target, then read each delta
back as a source-level cause on the piece's own blocks.

Deltas (one unit of cost each), all on our traced pieces:
  prio   i +N/-N    the piece's weight-pass priority (refs x loop weight; BACKEND 3.2) moved past one neighbour
  drop   i          benefit -> <= 0: the piece is not served (uses against spill cost; BACKEND 3.1)
  pass   i P        decided in worklist P instead of its own: the web is cut at the re-split that ends the earlier
                    worklist (P later), or is whole before it (P earlier)
  apart  i j        a conflict removed: the two ranges no longer overlap (a range boundary between them)
  unnote i who      one neighbour note (a 'one' last-register or 'pref' term) no longer counts at i's pick: the
                    neighbour is decided first, does not exist yet, or no longer overlaps
  unfix  i R        R no longer excluded over the whole piece: the image piece does not cross the call / fixed tuple
  block  i R        R (our pick) unavailable: the image holds a value there the trace does not have (a new candidate)
  serve  i B        an unserved piece given benefit +B and served over its weight-pass range (--target only); for such a
                    target also `drop` of its starver (a re-split trigger holding the target register at or after its
                    worklist), alone and together with the serve (w4c r93). On a piece synthesized from the weight-pass
                    states (a re-split piece the serve loop never reached) whose own benefit is positive, the +B is only
                    the replay's mechanism (it holds such a piece at benefit <= 0): the delta is an ORDER fact, reported
                    as `order`: the piece decided before the trigger that ends its worklist (w1g r116)
  lift   i (k, d)   cross-worklist order (w2l r125): a synthesized piece that sits unreached across worklists
                    wpass..npass is decided in worklist k at priority +d, above that worklist's trigger and the pieces
                    served ahead of it that hold the target register; reported with the margin d and the piece whose
                    register it takes (draw_production _max_cell_index#55: worklist 13, +23, displaces
                    _available_height#59). Proposed only for --target pieces, so untargeted runs are unchanged
  split  i (R, P)    the web is cut at a region boundary (sl r1): its references in blocks R (a loop, with its entry
                    block) become a piece of their own, decided in worklist P (P None: not served, a memory piece, the
                    image's spilled loop piece); the rest keeps i's place. Conflicts follow the blocks: a neighbour
                    busy only in R no longer meets i, one busy only outside R no longer meets the new piece. A piece
                    whose own copy preference names only i (next to R) loses it when the new piece is decided after it
                    (the partner not yet coloured, as unown). Proposed for a holder of a target's register, at the
                    target's range with and without its entry block (on_left_click: _id#21 at the base_id loop b47-b52)
prio/drop/pass are passmodel.served_pieces(tr, **edits) inputs (dprio, dben, dpass; State.edits); the others
change the replay's conflict / base / note inputs for one run and are restored after.

Targets:
  solve TRACE_DIR CORPUS_DIR ADDR       the image's registers (inverse.targets: fe rows, matched webs)
  check BEFORE_DIR AFTER_DIR SYM        calibration: AFTER's own registers as targets on BEFORE's trace (pieces
                                        aligned in serving order, see align), and the deltas found compared with
                                        the traced input deltas between the two
Targets the replay already misses on unchanged inputs are left out (the model's error, not the image's).

Search: from the replay's serving order, the first disagreements (inverse.involved: holders of the image register,
pieces the image gives a register the pick preferred, the neighbour that takes a register from a preference) give
pairs "A above B"; each pair proposes prio deltas on either side sized to the current effective gap (key tie
included), a pass move when the two sit in different worklists, a drop of the holder or apart from it; each
disagreeing piece also proposes unfix (image register outside its base), block (our register) and unnote (notes
on the image register). A beam keeps states that gain targets, or move the first disagreement later at a loss of
at most 3 (--depth, --beam, --budget); the reported set is the smallest (then least magnitude, worklist moves
weighted 16 each) at the best agreement, pruned of deltas it does not need. The pairs are re-derived from each
state's replay, so later decisions are reached ("the whole function, not just the first decision").

Source reading (per delta of the best set): priority +N -> blocks where the piece is referenced, ranked by
A = n_b f_b, as "k more weight-2 refs in blocks X-Y (depth d, lines ..)", or "range ends before live-through
blocks worth N"; -N -> "k fewer refs in block b" or "range extended through blocks worth N"; drop -> the blocks
whose uses carry its benefit; pass -> the re-split serve that ends the earlier worklist; apart -> the blocks and
lines where the two overlap; unfix/block -> the piece's range blocks and lines. Each priority reading is
then realized as an inverse.py block edit (n_b cross terms included) and replayed with the rest of the set; the
report says whether the realized edit keeps the gain. It is a screen: a source spelling must still produce it.
"""
import sys, os, re, json, math, time, pickle, argparse, collections
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)
import truth
import inverse
import passmodel
import cutgate

ORDER = inverse.ORDER


# ------------------------------------------------------------------------------------------------ state
class State:
    """a set of per-piece deltas: prio {i: d}, drop {i}, dpass {i: P}, apart {(i, j)}, unnote {(i, who)},
    unfix {(i, R)} (R no longer excluded from i's range), block {(i, R)} (R taken from i by a value the trace lacks)"""
    __slots__ = ('prio', 'drop', 'dpass', 'apart', 'unnote', 'unfix', 'block', 'serve', 'lift', 'split')

    def __init__(self, prio=None, drop=None, dpass=None, apart=None, unnote=None, unfix=None, block=None, serve=None,
                 lift=None, split=None):
        self.prio = dict(prio or {})
        self.drop = set(drop or ())
        self.dpass = dict(dpass or {})
        self.apart = set(apart or ())
        self.unnote = set(unnote or ())
        self.unfix = set(unfix or ())
        self.block = set(block or ())
        self.serve = dict(serve or {})
        self.lift = dict(lift or {})   # i -> (worklist k, priority delta d): cross-worklist order (w2l r125)
        self.split = set(split or ())  # (i, R blocks tuple, worklist P or None): the web cut at a region (sl r1)

    def copy(self):
        return State(self.prio, self.drop, self.dpass, self.apart, self.unnote, self.unfix, self.block, self.serve,
                     self.lift, self.split)

    def key(self):
        return (tuple(sorted(self.prio.items())), tuple(sorted(self.drop)), tuple(sorted(self.dpass.items())),
                tuple(sorted(self.apart)), tuple(sorted(self.unnote)), tuple(sorted(self.unfix)), tuple(sorted(self.block)),
                tuple(sorted(self.serve.items())), tuple(sorted(self.lift.items())),
                tuple(sorted(self.split, key=repr)))

    def with_(self, kind, i, v=None):
        s = self.copy()
        if kind == 'prio':
            s.prio[i] = s.prio.get(i, 0) + v
            if s.prio[i] == 0:
                del s.prio[i]
        elif kind == 'drop':
            s.drop.add(i)
        elif kind == 'pass':
            s.dpass[i] = v
        elif kind == 'apart':
            s.apart.add((min(i, v), max(i, v)))
        elif kind == 'unnote':
            s.unnote.add((i, v))
        elif kind == 'unfix':
            s.unfix.add((i, v))
        elif kind == 'block':
            s.block.add((i, v))
        elif kind == 'serve':
            s.serve[i] = v
        elif kind == 'lift':
            s.lift[i] = v
        elif kind == 'split':
            s.split.add((i, v[0], v[1]))
        return s

    def without(self, kind, i, v=None):
        s = self.copy()
        if kind == 'prio':
            del s.prio[i]
        elif kind == 'drop':
            s.drop.discard(i)
        elif kind == 'pass':
            del s.dpass[i]
        elif kind == 'apart':
            s.apart.discard((i, v))
        elif kind == 'unnote':
            s.unnote.discard((i, v))
        elif kind == 'unfix':
            s.unfix.discard((i, v))
        elif kind == 'serve':
            del s.serve[i]
        elif kind == 'lift':
            del s.lift[i]
        elif kind == 'split':
            s.split.discard((i, v[0], v[1]))
        else:
            s.block.discard((i, v))
        return s

    def cost(self):
        return len(self.prio) + len(self.drop) + len(self.dpass) + len(self.apart) + len(self.unnote) + len(self.unfix) + len(self.block) + len(self.serve) + len(self.lift) + len(self.split)

    def mag(self):
        return sum(abs(v) for v in self.prio.values()) + sum(abs(d) for k, d in self.lift.values())

    def items(self):
        return [('prio', i, d) for i, d in sorted(self.prio.items())] + [('drop', i, None) for i in sorted(self.drop)] + \
               [('pass', i, p) for i, p in sorted(self.dpass.items())] + [('apart', i, j) for i, j in sorted(self.apart)] + \
               [('unnote', i, w) for i, w in sorted(self.unnote)] + [('unfix', i, r) for i, r in sorted(self.unfix)] + \
               [('block', i, r) for i, r in sorted(self.block)] + [('serve', i, b) for i, b in sorted(self.serve.items())] + \
               [('lift', i, v) for i, v in sorted(self.lift.items())] + \
               [('split', i, (R, P)) for i, R, P in sorted(self.split, key=repr)]

    def edits(self, F):
        """the state as passmodel.served_pieces(tr, **edits) keyword arguments (prio, benefit, worklist deltas;
        apart/unnote are not simulate inputs and are listed separately)"""
        return dict(dprio=dict(self.prio), dben={i: -F.S[i]['benefit'] for i in self.drop}, dpass=dict(self.dpass))


COVER_FIXED = [False]   # --cover-fixed (sl r1)


def synth_base(F, i):
    """the registers a piece the trace never served may take: every register but ebp, its fixed exclusions not being
    traced. With --cover-fixed (sl r1): less the fixed exclusions of the smallest served piece whose blocks cover its
    own (a range over the same tuples crosses the same calls / shifts / divides; on_left_click's strength-reduced
    pointer over the base_id loop, whose `1 << (base_id % 32)` and `/ 32` fix ecx, eax and edx, as _base_id#24's
    base shows)"""
    base = set(ORDER) - {'ebp'}
    if COVER_FIXED[0] and F.mb[i]:
        cov = [j for j in range(len(F.S)) if j != i and F.S[j]['reg'] and F.base[j] is not None and F.mb[i] <= F.mb[j]]
        if cov:
            j = min(cov, key=lambda j: (len(F.mb[j]), j))
            base &= F.base[j]
    return base


COPY = '@copy:'   # (step2 solve) an unnote of this prefix + R: the piece GAINS an own copy preference for R (add a copy)
OWN = '@own:'   # an unnote of this prefix + R: the piece's own copy preference for R is dropped (unown)


def run(F, st, extra=None):
    """replay with the state's deltas (extra: (dprio, dben) added from a realized block edit). apart removes a
    conflict pair for the replay; unnote removes one neighbour note from a piece's pick (both restored after)"""
    S = F.S
    dprio = dict(st.prio)
    dben = {i: -S[i]['benefit'] for i in st.drop}
    if extra:
        for i, d in extra[0].items():
            dprio[i] = dprio.get(i, 0) + d
        for i, d in extra[1].items():
            dben[i] = dben.get(i, 0) + d
    dpass = st.dpass
    serve = st.serve
    if st.lift:
        # a lift is a serve (as an order delta) decided in worklist k at priority +d
        dpass = dict(st.dpass)
        serve = dict(st.serve)
        for i, (k, d) in st.lift.items():
            dpass[i] = k
            dprio[i] = dprio.get(i, 0) + d
            serve.setdefault(i, 1)
            # decided before its starving re-split, the piece is never cut: its re-split children are not made
            for j in lift_children(F, i):
                dben[j] = -S[j]['benefit'] - 1
    saved_nb = {}
    saved_own = {}
    n0 = len(S)
    sp = apply_split(F, st.split, saved_own) if st.split else None
    for i, who in st.unnote:
        if who.startswith(OWN):
            # the own copy preference for R is not given: its copy partner is not coloured R yet when i is picked
            # (the pick rule, MATCHING_GUIDE 3.4 / BACKEND 101.7; sm-g3)
            if i not in saved_own:
                saved_own[i] = S[i]['own']
            S[i]['own'] = {r: v for r, v in S[i]['own'].items() if r != who[len(OWN):]}
            continue
        if i not in saved_nb:
            saved_nb[i] = S[i]['nb']
        S[i]['nb'] = [x for x in S[i]['nb'] if x[1] != who]
    saved_base = {}
    saved_srv = {}
    for i, b in serve.items():
        # an unserved piece given benefit > 0: served over its weight-pass range, against every served piece whose
        # register is busy there; base = every register but ebp (its fixed exclusions are not traced)
        rng = F.label_range(S[i]['label'], F.q[i]) if F.q[i] is not None else set(S[i]['mblocks'])
        saved_srv[i] = (S[i]['reg'], F.base[i], F.mb[i], set(F.conf[i]))
        S[i]['reg'] = 'new'
        F.base[i] = synth_base(F, i)
        F.mb[i] = set(rng)
        for j in range(len(S)):
            if j != i and S[j]['reg'] and F.mb[j] & F.mb[i]:
                F.conf[i].add(j)
                F.conf[j].add(i)
        if is_order(F, i) and i not in st.lift:
            # an order delta (w1g r116): the piece is decided before the trigger that ends its worklist, so it is
            # replayed with the priority that puts it above that trigger (its own benefit is already positive)
            j = starver_of(F, i)
            if j is not None:
                dprio[i] = max(dprio.get(i, 0), S[j]['prio'] - S[i]['prio'] + 1)
    for i, j in st.apart:
        # after the serves: a serve re-adds a conflict with every served piece busy in its blocks, and an apart from
        # one of them must still hold (sl r1: on_left_click's pointer served apart from _id#21)
        F.conf[i].discard(j)
        F.conf[j].discard(i)
    for i, r in list(st.unfix) + list(st.block):
        if i not in saved_base:
            saved_base[i] = F.base[i]
            F.base[i] = set(F.base[i] or ())
    for i, r in st.unfix:
        F.base[i].add(r)
    for i, r in st.block:
        F.base[i].discard(r)
    try:
        reg, order, _ = F.simulate(dprio, None, dben, trace=True, dpass=dpass)
        if getattr(F, 'cuts', None):
            # the pressure cut's gate on this replay's order (cutgate): restore the registers whose cuts no longer
            # apply and replay again, until the set is stable
            extra = set(serve)   # pieces the trace left unserved count only once a serve delta serves them
            seen = set()
            for _ in range(4):
                lift = cutgate.lifted(F, reg, order, extra)
                key = tuple(sorted((k, tuple(sorted(v))) for k, v in lift.items()))
                if not lift or key in seen:
                    break
                seen.add(key)
                for k, regs in lift.items():
                    if k not in saved_base:
                        saved_base[k] = F.base[k]
                    F.base[k] = set(saved_base[k] or ()) | regs
                reg, order, _ = F.simulate(dprio, None, dben, trace=True, dpass=dpass)
                F.last_lift = lift
        for i in st.lift:
            # the children's code is the lifted piece's: they read as its register
            for j in lift_children(F, i):
                reg[j] = reg.get(i)
    finally:
        for i, b in saved_base.items():
            F.base[i] = b
        for i, (r0, b0, m0, c0) in saved_srv.items():
            for j in F.conf[i] - c0:
                F.conf[j].discard(i)
            S[i]['reg'], F.base[i], F.mb[i], F.conf[i] = r0, b0, m0, c0
        for i, j in st.apart:
            F.conf[i].add(j)
            F.conf[j].add(i)
        for i, nb in saved_nb.items():
            S[i]['nb'] = nb
        for i, own in saved_own.items():
            S[i]['own'] = own
        if sp is not None:
            undo_split(F, sp, n0)
    if st.split:
        # the cut pieces are the replay's own: report the web's traced pieces only
        order = [i for i in order if i < n0]
        reg = {i: r for i, r in reg.items() if i < n0}
    return reg, order


def apply_split(F, splits, saved_own):
    """the split deltas (sl r1): for each (i, R, P), web i's blocks in R become a new piece (appended to F.S and the
    per-piece tables), decided in worklist P (None: not served); conflicts follow the blocks. -> undo record"""
    S = F.S
    rec = dict(mb={}, conf=[], lab=[])
    for i, R, P in sorted(splits, key=repr):
        Rs = set(R) & F.mb[i]
        if not Rs:
            continue
        keep = F.mb[i] - Rs
        k = len(S)
        new = dict(S[i])
        new.update(label='%s/b%d-%d' % (S[i]['label'], min(Rs), max(Rs)), split=False, nb=list(S[i]['nb']),
                   own=dict(S[i]['own']), npass=P if P is not None else S[i]['npass'], mblocks=sorted(Rs),
                   reg=S[i]['reg'] if P is not None else None, cut_of=i)
        S.append(new)
        F.base.append(set(F.base[i]) if F.base[i] is not None else None)
        F.mb.append(Rs)
        F.born.append(F.born[i])
        F.q.append(F.q[i])
        F.lab2i[new['label']] = k
        rec['lab'].append(new['label'])
        if i not in rec['mb']:
            rec['mb'][i] = F.mb[i]
        F.mb[i] = keep
        for j in list(F.conf[i]):
            if F.mb[j] & Rs:
                F.conf[k].add(j)
                F.conf[j].add(k)
                rec['conf'].append((k, j, True))
            if not (F.mb[j] & keep):
                F.conf[i].discard(j)
                F.conf[j].discard(i)
                rec['conf'].append((i, j, False))
        # an own copy preference whose only partner is i next to R: the partner (now the new piece) is decided after
        # the piece, or never coloured, so the preference is not given (as unown)
        r = S[i]['reg']
        near = Rs | {b + 1 for b in Rs} | {b - 1 for b in Rs}
        for j in range(len(S) - 1):
            if j == i or not S[j]['reg'] or r not in S[j]['own']:
                continue
            if not (F.mb[j] & near) or F.mb[j] & keep:
                continue
            if P is not None and P <= S[j]['npass']:
                continue
            ps = own_partners(F, j, r, extra=rec['mb'])
            if ps == [i]:
                if j not in saved_own:
                    saved_own[j] = S[j]['own']
                S[j]['own'] = {x: v for x, v in S[j]['own'].items() if x != r}
    return rec


def undo_split(F, rec, n0):
    for k, j, added in reversed(rec['conf']):
        if added:
            F.conf[k].discard(j)
            F.conf[j].discard(k)
        else:
            F.conf[k].add(j)
            F.conf[j].add(k)
    for i, mb in rec['mb'].items():
        F.mb[i] = mb
    for lab in rec['lab']:
        F.lab2i.pop(lab, None)
    for k in range(n0, len(F.S)):
        F.conf.pop(k, None)
    del F.S[n0:], F.base[n0:], F.mb[n0:], F.born[n0:], F.q[n0:]


def agree(tgt, reg):
    return sum(1 for i, r in tgt.items() if reg.get(i) == r)


def first(tgt, reg, order):
    """position in the serving order of the first target the replay misses"""
    return next((p for p, i in enumerate(order) if i in tgt and reg.get(i) != tgt[i]), len(order))


# ------------------------------------------------------------------------------------------------ moves
def eff(F, st, i):
    return F.S[i]['prio'] + st.prio.get(i, 0)


def passof(F, st, i):
    return st.dpass.get(i, F.S[i]['npass'])


def moves(F, st, tgt, reg, order, nfirst=3):
    """candidate single deltas from the first disagreements of this state's replay"""
    S = F.S
    dis, inv, pairs = inverse.involved(F, tgt, reg, order, nfirst)
    out = set()
    passes = sorted({s['npass'] for s in S})
    for a, b, rel, why in pairs:
        if a in st.drop or b in st.drop:
            continue
        pa, pb = passof(F, st, a), passof(F, st, b)
        if pa == pb:
            gap = eff(F, st, b) - eff(F, st, a)
            need = gap + (0 if S[a]['key'] > S[b]['key'] else 1)
            if need > 0:
                out.add(('prio', a, need))
                out.add(('prio', b, -need))
        elif pa > pb:
            # a is decided in a later worklist: a range boundary (a whole earlier), or b cut later
            out.add(('pass', a, pb))
            out.add(('pass', b, pa))
        if why.startswith('holds') and S[b]['reg'] and S[b]['benefit'] > 0:
            out.add(('drop', b, None))
            # or the two no longer overlap: a range boundary between them
            if (min(a, b), max(a, b)) not in st.apart and F.mb[a] & F.mb[b]:
                out.add(('apart', a, b))
            # or the holder's web is cut at the region of a's range (sl r1): its piece there is a memory piece, or
            # decided in its own worklist apart from the rest
            for R in split_regions(F, a, b):
                if not split_overlaps(st, b, R):
                    out.add(('split', b, (R, None)))
                    out.add(('split', b, (R, S[b]['npass'])))
    for i in tgt:
        if not S[i]['reg'] and i not in st.serve and i not in st.lift and reg.get(i) != tgt[i]:
            out.add(('serve', i, 1 - S[i]['benefit']))
            # with the web holding the target register cut at the piece's region, in one step (sl r1): served alone
            # it meets the holder; the holder cut alone leaves it unserved
            for j in F.conf[i]:
                if reg.get(j) == tgt[i] and S[j]['reg']:
                    for R in split_regions(F, i, j):
                        if not split_overlaps(st, j, R):
                            out.add(('servesplit', (i, j), (R, None)))
            # the starver (w4c r93, W2b r80): a re-split trigger at or after the unserved piece's weight pass that took
            # the target register; with its benefit <= 0 it is not served, so it neither holds the register nor ends
            # its pass (synch: const 6#43 -> edi ends worklist 9 and starves this; unserved, header ends it instead)
            for j, t in enumerate(S):
                if (t['split'] and t['reg'] == tgt[i] and t['npass'] >= S[i]['npass'] and t['benefit'] > 0
                        and j not in st.drop and j not in tgt):
                    out.add(('drop', j, None))
                    # with the serve in one step: neither alone moves a target (the starver dropped leaves the piece
                    # unserved; the piece served alone still meets the starver's register)
                    out.add(('starve', (j, i), 1 - S[i]['benefit']))
    for i, R in tgt.items():
        if R is not None and is_order(F, i) and reg.get(i) != R and i not in st.lift:
            for k, d, j in lift_moves(F, i, R):
                out.add(('lift', i, (k, d)))
    for i, R in tgt.items():
        # a =mem target the replay serves: the image does not serve it (benefit <= 0: fewer uses or a dearer spill;
        # w7b, tut_win's y and x)
        if R is None and reg.get(i) and i not in st.drop:
            out.add(('drop', i, None))
    for i in dis:
        R = tgt.get(i)
        cut = [c for c in getattr(F, 'cuts', {}).get(i, ()) if R in c.regs]
        if cut:
            # R was cut by the byte-register pressure count (BACKEND 95.1, --avail): the routes that lift the gate
            # (the counted holder decided after the piece, or one more live candidate) instead of `unfix`
            out |= cutgate.moves(F, st, i, R, reg, order, eff, passof)
        elif F.base[i] is not None and R not in F.base[i] and (i, R) not in st.unfix:
            # the image register is excluded from the whole piece (a call, a fixed-register tuple, a byte use)
            out.add(('unfix', i, R))
        # the pick took a register before the image's in class order or by score: something the trace lacks holds it
        r0 = reg.get(i)
        if r0 and r0 != R and (i, r0) not in st.block:
            out.add(('block', i, r0))
        # the pick's own copy preference for our register: a traced term that holds only while the copy partner is
        # coloured first (the G3 `block` read as a pick-rule order fact, sm-g3)
        if r0 and r0 != R and r0 in S[i]['own'] and (i, OWN + r0) not in st.unnote:
            out.add(('unnote', i, OWN + r0))
            # the same fact as a cut (sl r1): the partner's piece next to i is decided after i's worklist
            for j in own_partners(F, i, r0):
                Rj = partner_run(F, j, i)
                if Rj and not split_overlaps(st, j, Rj):
                    out.add(('split', j, (Rj, passof(F, st, i) + 1)))
        # neighbour notes that make the image's register dear for this pick
        for kind, who, r, v in S[i]['nb']:
            if r == tgt.get(i) and (i, who) not in st.unnote:
                out.add(('unnote', i, who))
    for i in dis:
        p = passof(F, st, i)
        k = passes.index(S[i]['npass']) if S[i]['npass'] in passes else None
        if k is not None:
            for kk in (k - 1, k + 1):
                if 0 <= kk < len(passes) and passes[kk] != p:
                    out.add(('pass', i, passes[kk]))
    return sorted(out, key=repr)


def split_overlaps(st, i, R):
    """a split of i over blocks meeting R is already in the state (cuts of one web are disjoint regions)"""
    return any(x[0] == i and set(x[1]) & set(R) for x in st.split)


def split_regions(F, a, b):
    """the regions a split of holder b proposes for target a: b's blocks over a's range, with and without the block
    before it (a loop's entry test); only proper parts of b"""
    mb = F.mb[b]
    if not (F.mb[a] & mb):
        return []
    lo, hi = min(F.mb[a]), max(F.mb[a])
    out = []
    for l in (lo, lo - 1):
        R = tuple(sorted(n for n in mb if l <= n <= hi))
        if R and len(R) < len(mb) and R not in out:
            out.append(R)
    return out


def partner_run(F, j, i):
    """partner j's referenced blocks next to piece i: the consecutive run of blocks (in its weight pass) with references
    to j that starts at a block of i or next to it -> tuple or None"""
    q = F.q[j]
    lab = F.S[j]['label']
    if q is None:
        return None
    near = set(F.mb[i]) | {b + 1 for b in F.mb[i]} | {b - 1 for b in F.mb[i]}
    bl = sorted((b['num'] for b in F.passes[q] if lab in b['R'] and b['num'] != 65535))
    run_ = []
    for n in bl:
        if not run_:
            if n in near:
                run_ = [n]
        elif n == run_[-1] + 1:
            run_.append(n)
        else:
            break
    return tuple(run_) if run_ and len(run_) < len(F.mb[j]) else None


def search(F, tgt, beam=16, depth=8, budget=120.0, nfirst=3, slack=3):
    t0 = time.time()
    seen = {}

    def ev(st):
        k = st.key()
        if k not in seen:
            reg, order = run(F, st)
            seen[k] = (agree(tgt, reg), st, reg, order, first(tgt, reg, order))
        return seen[k]
    wl = sorted({x['npass'] for x in F.S})
    wi = {p: k for k, p in enumerate(wl)}
    # magnitude: priority units, and 16 per worklist a piece is moved (a near split point before a far one)
    magf = lambda st: st.mag() + 16 * sum(abs(wi[p] - wi[F.S[i]['npass']]) for i, p in st.dpass.items())
    # at equal cost a traced route (unown, a pick term) before a block (a value the trace lacks; sm-g3)
    rank = lambda r: (-r[0], -r[4], r[1].cost(), len(r[1].block), magf(r[1]))
    root = ev(State())
    best = root
    frontier = [root]
    stopped = 'depth'
    for d in range(depth):
        nxt = []
        for ag, st, reg, order, fi in frontier:
            for kind, i, v in moves(F, st, tgt, reg, order, nfirst):
                if time.time() - t0 > budget:
                    stopped = 'budget'
                    break
                if kind == 'starve':
                    s2 = st.with_('drop', i[0], None).with_('serve', i[1], v)
                elif kind == 'servesplit':
                    s2 = st.with_('serve', i[0], 1 - F.S[i[0]]['benefit']).with_('split', i[1], v)
                else:
                    s2 = st.with_(kind, i, v)
                r = ev(s2)
                # progress: more targets, or the first disagreement later in the serving order at a small loss
                # (a decision fixed whose consequences a later delta repairs)
                if r[0] > ag or (r[0] >= ag - slack and r[4] > fi):
                    nxt.append(r)
            if stopped == 'budget':
                break
        if not nxt:
            stopped = 'no move gains' if stopped != 'budget' else stopped
            break
        uniq = {}
        for r in sorted(nxt, key=rank):
            uniq.setdefault(r[1].key(), r)
        frontier = list(uniq.values())[:beam]
        if rank(frontier[0]) < rank(best):
            best = frontier[0]
        if best[0] == len(tgt) or stopped == 'budget':
            stopped = 'all targets' if best[0] == len(tgt) else stopped
            break
    # the smallest set for the best agreement (the beam's own order prefers progress in the serving order)
    bkey = lambda r: (-r[0], r[1].cost(), len(r[1].block), magf(r[1]), -r[4])
    best = min(seen.values(), key=bkey)
    # prune: drop deltas the best set does not need
    st = best[1]
    changed = True
    while changed:
        changed = False
        for kind, i, v in st.items():
            s2 = st.without(kind, i, v)
            if ev(s2)[0] >= best[0] and ev(s2)[4] >= best[4]:
                st = s2
                best = ev(s2)
                changed = True
                break
    alts = []
    for r in sorted(seen.values(), key=bkey):
        if r[0] > root[0] and r[1].key() != best[1].key():
            alts.append(r)
        if len(alts) >= 4:
            break
    return dict(root=root, best=best, alts=alts, nstates=len(seen), seconds=time.time() - t0, stopped=stopped)


# ------------------------------------------------------------------------------------------------ source reading
def pass_blocks(F, i):
    q = F.q[i]
    if q is None:
        return []
    return F.passes[q]


def groups(bl, pick):
    """consecutive blocks (in the pass's block order) of equal depth satisfying pick -> [(blocks)]"""
    out = []
    cur = []
    for b in bl:
        if pick(b) and (not cur or cur[-1]['depth'] == b['depth']):
            cur.append(b)
        else:
            if cur:
                out.append(cur)
            cur = [b] if pick(b) else []
    if cur:
        out.append(cur)
    return out


LINE_OFF = [0]   # traced line + LINE_OFF = source line (solve: calibrated on our listing as truth.match_side does)


def line_offset(f, tr):
    import binmodel
    X = binmodel.extract(f, 'ours')
    if X is None or not X['code'].lines:
        return 0
    allL = set(X['code'].lines.values())
    first = min(allL)
    S = tr['served']
    best = max([0] + list(range(first - 8, first + 3)), key=lambda d: sum(1 for s in S if s['reg'] for l, _ in s['lines'] if l + d in allL))
    return best


def lines_of(bs):
    ls = sorted({l + LINE_OFF[0] for b in bs for l in b['lines']})
    if not ls:
        return '-'
    return '%d-%d' % (ls[0], ls[-1]) if ls[0] != ls[-1] else str(ls[0])


def span(bs):
    return 'b%d' % bs[0]['num'] if len(bs) == 1 else 'b%d-%d' % (bs[0]['num'], bs[-1]['num'])


def read_prio(F, i, d, cap=4):
    """-> list of (text, block edit for inverse.apply_edits)"""
    S = F.S
    lab = S[i]['label']
    bl = [b for b in pass_blocks(F, i) if b['num'] != 65535]
    out = []
    if not bl:
        return [('weight pass of the piece not found (q None): no block reading', None)]
    if d > 0:
        refd = groups(bl, lambda b: lab in b['R'])
        refd.sort(key=lambda g: -max(b['nb'] * b['f'] for b in g))
        for g in refd[:cap]:
            b = max(g, key=lambda b: b['nb'] * b['f'])
            A = b['nb'] * b['f']
            k = int(math.ceil(d / (2.0 * A)))
            out.append(('+%d weighted: %d more ref%s (weight 2) in %s (depth %d, A %d, lines %s)' % (
                d, k, '' if k == 1 else 's', span(g), b['depth'], A, lines_of(g)), ('w', b['num'], lab, 2 * k)))
        # a shorter range: live-through blocks at either end of the piece's range, accumulated until worth d
        idx = [k for k, b in enumerate(bl) if lab in b['R'] or lab in b['L']]
        if idx:
            for side, seq in (('start', bl[min(idx):max(idx) + 1]), ('end', list(reversed(bl[min(idx):max(idx) + 1])))):
                acc = 0
                st = []
                for b in seq:
                    if lab in b['R']:
                        break
                    st.append(b)
                    acc += b['nb'] * b['f']
                    if acc >= d:
                        break
                if st and acc >= d:
                    st = sorted(st, key=lambda b: b['num'])
                    out.append(('+%d weighted: the range starts/ends later at its %s, off live-through %s (worth %d, lines %s)' % (
                        d, side, span(st), acc, lines_of(st)), [('drop_L', b['num'], lab) for b in st]))
    else:
        n = -d
        refd = [b for b in bl if lab in b['R']]
        refd.sort(key=lambda b: -(b['nb'] * b['f']))
        for b in refd[:cap]:
            A = b['nb'] * b['f']
            k = int(math.ceil(n / (2.0 * A)))
            can = b['R'][lab] // 2
            out.append(('%d weighted: %d fewer ref%s in b%d (depth %d, A %d, lines %s%s)' % (
                d, k, '' if k == 1 else 's', b['num'], b['depth'], A, lines_of([b]),
                '' if k < can else '; it has only %d: the block drops out of the range' % can), ('w', b['num'], lab, -2 * k) if k < can else ('drop', b['num'], lab)))
        nums = [b['num'] for b in bl]
        idx = [k for k, b in enumerate(bl) if lab in b['R'] or lab in b['L']]
        if idx:
            for side, seq in (('before', list(reversed(bl[:min(idx)]))), ('after', bl[max(idx) + 1:])):
                acc = 0
                st = []
                for b in seq:
                    st.append(b)
                    acc += b['nb'] * b['f']
                    if acc >= n:
                        break
                if st and acc >= n:
                    st = sorted(st, key=lambda b: b['num'])
                    out.append(('%d weighted: the range extended %s through %s (worth %d, lines %s)' % (
                        d, side, span(st), acc, lines_of(st)), [('span', b['num'], lab) for b in st]))
    return out


def read_drop(F, i):
    S = F.S
    lab = S[i]['label']
    bl = [b for b in pass_blocks(F, i) if lab in b.get('ben', {})]
    bl.sort(key=lambda b: -b['ben'][lab])
    parts = ['b%d %+d (depth %d, lines %s)' % (b['num'], b['ben'][lab], b['depth'], lines_of([b])) for b in bl[:5]]
    return 'benefit %d -> <= 0: fewer uses or a dearer spill; its uses: %s' % (S[i]['benefit'], '; '.join(parts) or '-')


def read_pass(F, i, p):
    S = F.S
    q0 = S[i]['npass']
    if p > q0:
        trig = [s for s in S if s['npass'] == q0 and s['split']]
        return 'decided in worklist %d, not %d: the piece forms at the re-split that ends worklist %d (trigger %s): its web is cut there, ' \
               'so a range boundary (a later first use or an earlier last use) at that point' % (p, q0, q0, trig[0]['label'] if trig else '?')
    trig = [s for s in S if p <= s['npass'] < q0 and s['split']]
    return 'decided in worklist %d, not %d: the web is not cut by the re-split%s before it (whole earlier): its range must not reach ' \
           'the blocks starved there' % (p, q0, (' at ' + ', '.join(t['label'] for t in trig[:3])) if trig else '')


def read_apart(F, i, j):
    S = F.S
    ov = sorted(F.mb[i] & F.mb[j])
    bs = [F.block_info(n) for n in ov]
    bs = [b for b in bs if b is not None]
    deep = max((b['depth'] for b in bs), default=0)
    return 'and %s (%s) no longer overlap: the image keeps them apart over blocks %s (%d blocks, max depth %d, lines %s); ' \
           'a range boundary there (one ends, or starts, outside those blocks; a re-split cut between them)' % (
               S[j]['label'], S[j]['reg'], ','.join('b%d' % n for n in ov[:8]) + (' ..' if len(ov) > 8 else ''), len(ov), deep, lines_of(bs))


def is_order(F, i):
    """a serve delta on a synthesized piece with a positive weight-pass benefit: the piece was never reached by the
    serve loop (its worklist ended first), so serving it is an order fact, not a benefit one (w1g r116)"""
    s = F.S[i]
    return bool(s.get('synthetic')) and s.get('wben', 0) > 0


def starver_of(F, i):
    """the re-split trigger that ends i's worklist, preferring one busy in i's blocks -> index or None"""
    S = F.S
    js = [j for j, t in enumerate(S) if t['split'] and t['npass'] == S[i]['npass'] and j != i]
    js.sort(key=lambda j: (not (F.mb[j] & F.mb[i]), j))
    return js[0] if js else None


def blocks_of(F, i):
    """the blocks a piece occupies once served (as run() serves it: its weight-pass range)"""
    S = F.S
    return set(F.label_range(S[i]['label'], F.q[i]) if F.q[i] is not None else S[i]['mblocks']) or set(F.mb[i])


def lift_children(F, i):
    """the traced pieces of i's symbol made by later re-splits over i's blocks (draw_production _max_cell_index#55 ->
    #b9, #1e): a lift decides i before the re-split, so they do not exist"""
    S = F.S
    s = S[i]
    key = ('lc', i)
    if key not in F.__dict__.setdefault('_lc', {}):
        mine = blocks_of(F, i) - {65535}
        w = s.get('wpass', s['npass'])
        F._lc[key] = [j for j, t in enumerate(S) if j != i and not t.get('synthetic') and t['name'] == s['name']
                      and F.q[j] is not None and F.q[j] > w and blocks_of(F, j) & mine]
    return F._lc[key]


def lift_moves(F, i, R, cap=6):
    """cross-worklist order deltas (w2l r125) for a synthesized never-reached piece i with target register R: for each
    worklist k from its weight pass to its own worklist, the priorities that put it above k's trigger and above each
    piece served ahead of the trigger in k that overlaps it and holds R (the trace's register) -> [(k, d, j)], the
    smallest margins first, j = the piece it must pass"""
    S = F.S
    s = S[i]
    lo, hi = s.get('wpass', s['npass']), s['npass']
    mine = blocks_of(F, i)
    out = []
    for k in sorted({t['npass'] for t in S if lo <= t['npass'] <= hi}):
        trig = [j for j, t in enumerate(S) if t['npass'] == k and t['split'] and j != i]
        if not trig:
            continue
        tp = max(S[j]['prio'] for j in trig)
        need = {}
        for j, t in enumerate(S):
            if j == i or t['npass'] != k or t['prio'] < tp:
                continue
            if t['split'] or (t['reg'] == R and F.mb[j] & mine):
                d = t['prio'] - s['prio'] + (0 if s['key'] > t['key'] else 1)
                if d > 0 and (d not in need or t['split']):
                    need[d] = j
        out += [(k, d, j) for d, j in need.items()]
    out.sort(key=lambda x: (x[1], x[0]))
    return out[:cap]


def read_lift(F, i, v, reg0=None, reg=None):
    S = F.S
    k, d = v
    s = S[i]
    trig = [j for j, t in enumerate(S) if t['npass'] == k and t['split']]
    tw = ('%s (priority %d)' % (S[trig[0]]['label'], S[trig[0]]['prio'])) if trig else '-'
    shown = ''
    if reg0 is not None and reg is not None:
        R = reg.get(i)
        mine = blocks_of(F, i)
        took = [j for j in range(len(S)) if j != i and reg0.get(j) == R and reg.get(j) != R and F.mb[j] & mine]
        if took:
            shown = '; displaces %s' % ', '.join('%s (priority %d, worklist %d, %s -> %s)' % (
                S[j]['label'], S[j]['prio'], S[j]['npass'], reg0.get(j), reg.get(j)) for j in took[:3])
    return ('CROSS-WORKLIST ORDER: never reached in worklists %d-%d (weight-pass benefit %+d, priority %d); decided in '
            'worklist %d (trigger %s) at priority %d -> %d: margin %+d (more uses in its blocks, fewer live-through '
            'blocks, or the competitor lower)%s' % (s.get('wpass', s['npass']), s['npass'], s.get('wben', 0), s['prio'],
                                                    k, tw, s['prio'], s['prio'] + d, d, shown))


def read_serve(F, i, b):
    S = F.S
    lab = S[i]['label']
    if is_order(F, i):
        j = starver_of(F, i)
        who = ('%s (priority %d, %s, worklist %d)' % (S[j]['label'], S[j]['prio'], S[j]['reg'] or 'memory', S[j]['npass'])
               if j is not None else 'its worklist\'s re-split trigger')
        gap = (' (short by %d)' % (S[j]['prio'] - S[i]['prio'] + 1)) if j is not None and S[j]['prio'] >= S[i]['prio'] else ''
        return 'ORDER: never reached by the serve loop (weight-pass benefit %+d, priority %d, worklist %d): %s ends the ' \
               'worklist first and takes the register. Served when decided before it: priority above it%s (a shorter ' \
               'range, fewer live-through blocks), or the trigger later / not in this worklist (the +%d is the ' \
               'replay\'s mechanism, not missing uses)' % (S[i]['wben'], S[i]['prio'], S[i]['npass'], who, gap, b)
    bl = [x for x in pass_blocks(F, i) if x['num'] != 65535 and (lab in x['R'] or lab in x['L'])]
    deep = sorted(bl, key=lambda x: -x['f'])[:4]
    return 'unserved (benefit %d) -> served: benefit +%d, i.e. uses worth %d more (a use costs its weight x f_b; a constant ' \
           'use 1 x f_b) or a cheaper reload; cheapest in its deepest blocks: %s' % (
               S[i]['benefit'], b, b, '; '.join('b%d f %d (depth %d, lines %s)' % (x['num'], x['f'], x['depth'], lines_of([x])) for x in deep) or '-')


def read_fix(F, i, r, unfix):
    S = F.S
    bs = [F.block_info(n) for n in sorted(F.mb[i])]
    bs = [b for b in bs if b is not None]
    rng = '%d blocks (b%d-b%d, max depth %d, lines %s)' % (len(bs), bs[0]['num'], bs[-1]['num'], max(b['depth'] for b in bs), lines_of(bs)) if bs else '-'
    if unfix:
        return '%s is excluded over the whole piece in ours (%s; traced available %s): the image piece does not cross ' \
               'the tuple that fixes it (a call for eax/ecx/edx, a shift count, a divide, a byte operand): a shorter range ' \
               'or a cut before that tuple. Range: %s' % (r, 'not in its base set', ' '.join(S[i]['avail']), rng)
    return '%s (ours) is not available to it in the image: a value the trace does not have (a new candidate: a named ' \
           'local, a value kept live, an unfolded temporary) or a fixed-register use holds %s over its range: %s' % (r, r, rng)


def own_partners(F, i, R, extra=None):
    """served pieces coloured R before i whose blocks meet or adjoin i's: the copy partners an own preference for R
    can come from (the trace records the preference, not its partner). extra: {j: blocks} for pieces whose blocks
    are cut (a split delta in progress: their traced blocks)"""
    S = F.S
    extra = extra or {}
    near = set(F.mb[i]) | {b + 1 for b in F.mb[i]} | {b - 1 for b in F.mb[i]}
    near.discard(65535)
    return [j for j in range(i) if S[j]['reg'] == R and set(extra.get(j, F.mb[j])) & near]


def read_unnote(F, i, who):
    S = F.S
    if who.startswith(COPY):
        return 'gains a copy preference for %s (+1, step2 solve only): an added copy between it and a value coloured %s ' \
               'next to its range (IL edit "add a copy"; ef r87)' % (who[len(COPY):], who[len(COPY):])
    if who.startswith(OWN):
        R = who[len(OWN):]
        ps = own_partners(F, i, R)
        return 'loses its own copy preference for %s (%+d): the copy partner is not yet coloured %s when it is picked ' \
               '(the partner decided after it: a later worklist or a lower priority), or the image has no such copy; ' \
               'partners coloured %s before it next to its blocks: %s' % (
                   R, S[i]['own'].get(R, 0), R, R, ', '.join('%s (worklist %d, priority %d, blocks %s)' % (
                       S[j]['label'], S[j]['npass'], S[j]['prio'], ','.join('b%d' % b for b in sorted(F.mb[j])[:6])) for j in ps) or 'none')
    notes = [(k, r, v) for k, w, r, v in S[i]['nb'] if w == who]
    j = F.lab2i.get(who)
    where = ''
    if j is not None:
        where = ' (%s: worklist %d, priority %d, traced %s)' % (who, S[j]['npass'], S[j]['prio'], S[j]['reg'])
    return 'loses the neighbour note %s%s at this pick: %s; the neighbour is decided before it (an earlier pass end, ' \
           'or a re-split cut makes it a later piece that does not exist yet) or it no longer overlaps' % (
               who, where, ', '.join('%s %s %+d' % (k, r, v * (100 if k == 'one' else 1)) for k, r, v in notes))


def read_split(F, i, v):
    """a split delta's source reading: where the web is cut, what each side holds, and the spellings that make the
    cut (a region boundary at the loop: a second variable for the loop, a redefinition at its entry)"""
    S = F.S
    R, P = v
    lab = S[i]['label']
    Rs = sorted(set(R) & F.mb[i])
    if not Rs:
        return 'no blocks of the piece in b%d-b%d' % (min(R), max(R))
    keep = sorted(F.mb[i] - set(Rs))
    q = F.q[i]
    bs = [b for b in F.passes[q] if b['num'] in set(Rs)] if q is not None else []
    bs = sorted(bs, key=lambda b: b['num']) or [b for b in (F.block_info(n) for n in Rs) if b is not None]
    refs = [(b['num'], b['R'].get(lab)) for b in bs if b['R'].get(lab)]
    who = sorted({S[j]['label'] for j in F.conf[i] if F.mb[j] & set(Rs) and not F.mb[j] & set(keep)})
    side = 'not served (a memory piece: the image spills it, a store at the cut and reloads inside)' if P is None \
        else 'decided in worklist %d (from %d)' % (P, S[i]['npass'])
    return ('cut at a region boundary: blocks %s (lines %s; references %s) become their own piece, %s; the rest '
            '(%d blocks, %s) keeps %s. No longer meets: %s. Source: a range boundary at the region entry (a second '
            'variable for the region, a redefinition at its entry, or the last use moved into it)' % (
                span(bs) if bs else '-', lines_of(bs), ','.join('b%d:%d' % x for x in refs) or 'none',
                side, len(keep), ('b%d-b%d' % (keep[0], keep[-1])) if keep else '-', S[i]['reg'],
                ', '.join(who[:8]) or 'none'))


def realize(F, st, tgt, i, edit):
    """replace the abstract prio delta of i by a block edit; -> agree"""
    if edit is None:
        return None
    s2 = st.copy()
    s2.prio.pop(i, None)
    edits = edit if isinstance(edit, list) else [edit]
    E = []
    for e in edits:
        if e[0] == 'drop_L':
            # the piece no longer live through the block: realized as the block leaving its range (gone from L)
            E.append(('gone_L', e[1], e[2]))
        else:
            E.append(e)
    plain = [e for e in E if e[0] != 'gone_L']
    dp, keys, dben, dpass, gone, newc = inverse.apply_edits(F, plain)
    if any(e[0] == 'gone_L' for e in E):
        EE = {}
        for e in E:
            if e[0] == 'gone_L':
                EE[('gone', e[1], e[2])] = 1
        P = F.prio_all(EE)
        for j, s in enumerate(F.S):
            q = F.q[j]
            if q is None:
                continue
            dd = P.get((q, s['label']), 0) - F.base_prio.get((q, s['label']), 0)
            if dd:
                dp[j] = dp.get(j, 0) + dd
    reg, order = run(F, s2, (dp, dben))
    return agree(tgt, reg)


# ------------------------------------------------------------------------------------------------ report
def report(F, tgt, res, head, realize_on=True):
    S = F.S
    out = [head]
    ag0, st0, reg0, order0, _ = res['root']
    ag, st, reg, order, _ = res['best']
    out.append('  targets %d; replay agrees on %d unchanged; best set %d deltas -> %d/%d (%d states, %.0fs, stop: %s)' % (
        len(tgt), ag0, st.cost(), ag, len(tgt), res['nstates'], res['seconds'], res['stopped']))
    dis = [i for i in order0 if i in tgt and reg0.get(i) != tgt[i]]
    out.append('  disagree unchanged (serving order): %s' % ', '.join('%s %s->%s' % (S[i]['label'], reg0.get(i), tgt[i]) for i in dis[:12]))
    for kind, i, v in st.items():
        if i >= len(S):   # a step2 piece target's synthetic index (bf2 r6: the piece-copy move)
            out.append('  DELTA %s piece target %d: %s (an added copy: the piece prefers %s at its pick)' % (kind, i - len(S), v, v.split(':', 1)[-1]))
            continue
        s = S[i]
        if kind == 'prio':
            out.append('  DELTA prio %-22s %+d (pass %d priority %d -> %d, benefit %d)' % (s['label'], v, s['npass'], s['prio'], s['prio'] + v, s['benefit']))
            for txt, edit in read_prio(F, i, v):
                r = realize(F, st, tgt, i, edit) if realize_on else None
                out.append('      %s%s' % (txt, '' if r is None else '  [realized: %d/%d%s]' % (r, len(tgt), ' keeps' if r >= ag else '')))
        elif kind == 'drop':
            out.append('  DELTA drop %-22s %s' % (s['label'], read_drop(F, i)))
        elif kind == 'pass':
            out.append('  DELTA pass %-22s %s' % (s['label'], read_pass(F, i, v)))
        elif kind == 'apart':
            out.append('  DELTA apart %-21s %s' % (s['label'], read_apart(F, i, v)))
        elif kind == 'unnote':
            out.append('  DELTA %s %-20s %s' % ('unown ' if v.startswith(OWN) else 'unnote', s['label'], read_unnote(F, i, v)))
        elif kind == 'unfix':
            out.append('  DELTA unfix %-21s %s' % (s['label'], read_fix(F, i, v, True)))
        elif kind == 'serve':
            out.append('  DELTA %s %-21s %s' % ('order' if is_order(F, i) else 'serve', s['label'], read_serve(F, i, v)))
        elif kind == 'lift':
            out.append('  DELTA lift %-22s %s' % (s['label'], read_lift(F, i, v, reg0, reg)))
        elif kind == 'split':
            out.append('  DELTA split %-21s %s' % (s['label'], read_split(F, i, v)))
        else:
            out.append('  DELTA block %-21s %s' % (s['label'], read_fix(F, i, v, False)))
    still = [i for i in order if i in tgt and reg.get(i) != tgt[i]]
    if still:
        out.append('  left: %s' % ', '.join('%s %s->%s' % (S[i]['label'], reg.get(i), tgt[i]) for i in still[:10]))
    for a in res['alts']:
        out.append('  alt %d/%d: %s' % (a[0], len(tgt), fmt(F, a[1])))
    return '\n'.join(out)


def fmt(F, st):
    S = F.S
    def one(k, i, v):
        if v is None:
            return '%s %s' % (k, S[i]['label'])
        if k == 'prio':
            return '%s %s %+d' % (k, S[i]['label'], v)
        if k == 'pass':
            return '%s %s ->%d' % (k, S[i]['label'], v)
        if k == 'apart':
            return 'apart %s / %s' % (S[i]['label'], S[v]['label'])
        if k == 'serve':
            if is_order(F, i):
                j = starver_of(F, i)
                return 'order %s before %s' % (S[i]['label'], S[j]['label'] if j is not None else 'its trigger')
            return 'serve %s +%d' % (S[i]['label'], v)
        if k in ('unfix', 'block'):
            return '%s %s %s' % (k, S[i]['label'], v)
        if k == 'lift':
            return 'lift %s worklist %d %+d' % (S[i]['label'], v[0], v[1])
        if k == 'split':
            return 'split %s at b%d-b%d -> %s' % (S[i]['label'], min(v[0]), max(v[0]),
                                                 'memory' if v[1] is None else 'worklist %d' % v[1])
        if v.startswith(OWN):
            return 'unown %s %s' % (S[i]['label'], v[len(OWN):])
        return 'unnote %s <- %s' % (S[i]['label'], v)
    return '; '.join(one(k, i, v) for k, i, v in st.items())


def as_json(F, tgt, res):
    S = F.S
    ag, st, reg, order, _ = res['best']
    ed = st.edits(F)
    return dict(targets=len(tgt), agree0=res['root'][0], agree=ag,
                deltas=[dict(kind=('order' if k == 'serve' and is_order(F, i) else k), piece=S[i]['label'], id=S[i]['num'],
                             epoch=S[i]['npass'] - 1, value=(S[v]['label'] if k == 'apart' else list(v) if k == 'split' else v))
                        for k, i, v in st.items()],
                edits={k: {str(i): x for i, x in d.items()} for k, d in ed.items()},
                left=[S[i]['label'] for i in order if i in tgt and reg.get(i) != tgt[i]])


def line_map(before, after):
    """source line numbers of BEFORE -> AFTER through difflib's equal blocks (the traced lines are file lines)"""
    import difflib
    a = open(before, encoding='latin-1').read().split('\n')
    b = open(after, encoding='latin-1').read().split('\n')
    m = {}
    for x, y, n in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
        for k in range(n):
            m[x + k + 1] = y + k + 1
    return m


def align(SA, SB, lmap=None):
    """served pieces of two traces of one function. inverse.align matches by name class and reference lines only,
    so the pieces of one re-split web (same lines) pair across worklists (spot_all r18/C_R: const 0 pass 25 with
    pass 38). Here: first the serving sequence itself (same class, lines, worklist and priority, in order), then
    by class with overlapping lines (Jaccard >= 0.3), nearest worklist, serving position and priority, cheapest
    first. lines: mapped through lmap (line_map of the two sources) when given, else the best global shift."""
    cls = lambda s: truth.cand_key(s)[0]
    if lmap is not None:
        d = 0
        LA = lambda s: tuple(sorted({lmap[l] for l, _ in s.get('lines', []) if l in lmap}))
    else:
        LA = None
    L = lambda s: tuple(sorted({l for l, _ in s.get('lines', [])}))
    if LA is None:
        best = None
        keys = {(cls(t), L(t)) for t in SB}
        for d in range(-8, 9):
            n = sum(1 for s in SA if (cls(s), tuple(x + d for x in L(s))) in keys)
            if best is None or n > best[0]:
                best = (n, d)
        d = best[1]
        LA = lambda s: tuple(x + d for x in L(s))
    bycls = collections.defaultdict(list)
    for j, t in enumerate(SB):
        bycls[cls(t)].append(j)
    pos = lambda S, i: i / float(max(1, len(S)))
    cand = []
    for i, s in enumerate(SA):
        la = set(LA(s))
        for j in bycls.get(cls(s), ()):
            t = SB[j]
            if bool(s['reg']) != bool(t['reg']):
                continue
            lb = set(L(t))
            jac = len(la & lb) / float(len(la | lb)) if (la or lb) else 1.0
            # overlapping lines, or the same worklist and priority out of order (lines are not reliable alone)
            if jac < 0.3 and not (s['npass'] == t['npass'] and s['prio'] == t['prio']):
                continue
            cost = (4 * abs(s['npass'] - t['npass']) + 2 * (s['prio'] != t['prio']) + (s['key'] != t['key'])
                    + 10 * abs(pos(SA, i) - pos(SB, j)) + 6 * (1 - jac))
            cand.append((cost, i, j))
    m = {}
    used = set()
    # first the serving sequence itself: an in-order alignment (difflib) of (class, worklist, priority, served)
    # sequences; traced lines are not used here (a tuple's line can be a header inline's: order_veh's _veh_id#10e
    # has lines 1001.. in one compile and 150.. in the other)
    import difflib
    sig = lambda s: (cls(s), s['npass'], s['prio'], bool(s['reg']))
    sm = difflib.SequenceMatcher(None, [sig(x) for x in SA], [sig(x) for x in SB], autojunk=False)
    for x, y, n in sm.get_matching_blocks():
        for k in range(n):
            m[x + k] = y + k
            used.add(y + k)
    # then the rest in order without the worklist number (a pass inserted early renumbers every later one)
    ra = [i for i in range(len(SA)) if i not in m]
    rb = [j for j in range(len(SB)) if j not in used]
    sig2 = lambda s: (cls(s), s['prio'], bool(s['reg']))
    sm = difflib.SequenceMatcher(None, [sig2(SA[i]) for i in ra], [sig2(SB[j]) for j in rb], autojunk=False)
    for x, y, n in sm.get_matching_blocks():
        for k in range(n):
            m[ra[x + k]] = rb[y + k]
            used.add(rb[y + k])
    for c, i, j in sorted(cand):
        if i in m or j in used:
            continue
        m[i] = j
        used.add(j)
    return m


def clean_targets(F, tgt):
    reg0 = F.simulate()
    bad = [i for i in tgt if reg0.get(i) != F.S[i]['reg']]
    return {i: r for i, r in tgt.items() if i not in bad and F.S[i]['reg']}, bad


# ------------------------------------------------------------------------------------------------ commands
def load_fn(d, sym):
    T = truth.load_trace(d)
    hits = [(k, f) for k, f in T.items() if sym in k[1]]
    if not hits:
        sys.exit('deltasearch: no traced function matching %s in %s' % (sym, d))
    if len(hits) > 1:
        ex = [h for h in hits if h[0][1] == sym]
        hits = ex or sorted(hits, key=lambda h: len(h[0][1]))
    return hits[0]


def unserved_piece(F, spec, wpass=None):
    """a target label the serving order lacks -> a synthetic unserved piece dict (served-piece format), or None.
    spec is a block-state label (name#id, e.g. a re-split piece that was starved) or NAME@LO-HI: the piece of
    symbol NAME (label prefix NAME#) whose weight-pass blocks overlap blocks LO..HI most (latest pass on ties), or
    NAME@LLO-HI: the same over the blocks that carry source lines LO..HI (LINE_OFF calibrated first)."""
    want = None
    if re.search(r'@L?\d+(-\d+)?$', spec):   # NAME@LO-HI / NAME@LLO-HI (labels such as ?MapTiles@@3HA#8a carry '@' too)
        name, rng = spec.rsplit('@', 1)
        byline = rng.startswith('L')
        lo, _, hi = rng.lstrip('L').partition('-')
        lo, hi = int(lo), int(hi or lo)
        if byline:
            # NAME@LLO-HI: source lines (listing lines, the traced line + the calibrated offset)
            want = lambda bl: {b['num'] for b in bl if any(lo <= ln + LINE_OFF[0] <= hi for ln in b['lines'])}
        else:
            want = lambda bl: {b['num'] for b in bl if lo <= b['num'] <= hi}
        match = lambda l: l.split('#')[0] == name
    else:
        match = lambda l: l == spec
    best = None
    for q, bl in F.passes.items():
        if wpass is not None and q != wpass:
            continue
        labs = {l for b in bl for l in list(b['R']) + list(b['L']) if match(l)}
        for l in labs:
            nums = {b['num'] for b in bl if l in b['R'] or l in b['L']} - {65535}
            # NAME@LO-HI: the closest block set (overlap over union, against the blocks of LO..HI that exist in this
            # weight pass: block numbers are not contiguous within a pass), then the later pass
            wq = want(bl) if want else None
            ov = len(nums & wq) if want else len(nums)
            if want and (not ov or not wq):
                continue
            k = (ov / float(len(nums | wq)) if want else ov, q)
            if best is None or k > best[0]:
                best = (k, l, q, nums)
    if best is None:
        return None
    _, lab, q, nums = best
    bl = [b for b in F.passes[q] if lab in b['R'] or lab in b['L']]
    ben = sum(b['ben'].get(lab, 0) for b in bl)
    lines = sorted({ln for b in F.tr['blocks'] if b['npass'] == q for x in b['refs'].get(lab, ()) if len(x) > 3
                    for ln in [x[3]] if ln is not None})
    nm = lab.split('#')[0]
    # its worklist: the last one before the next weight pass that carries a piece of the same symbol (the re-split
    # that starved it ends that worklist: synch _this#51, weight pass 2, starved at the pass-9 re-split, #55 in 10)
    # (w1g r116) the next weight pass that carries a piece of the same symbol OVER THESE BLOCKS (its re-split
    # children); a piece of the same symbol elsewhere (a sibling's children) does not end this one: social_ai
    # tmp4e4#ea (b221-b298, weight pass 16) lives to worklist 21, not 17 (tmp4e4#98/#ba at 18 are #e8's children)
    def carries(pb):
        return any(b['num'] in nums for b in pb for l in list(b['R']) + list(b['L']) if l.split('#')[0] == nm and l != lab)
    later = sorted(p for p, pb in F.passes.items() if p > q and carries(pb))
    if not later:
        later = sorted(p for p, pb in F.passes.items() if p > q and any(l.split('#')[0] == nm for b in pb for l in list(b['R']) + list(b['L'])))
    wl = later[0] - 1 if later else max([s['npass'] for s in F.S] + [q])
    kind = 'const' if nm.startswith('const') else 'tmp' if re.match(r'(tmp|sym|local)[0-9a-f]+$', nm) else 'var'
    # benefit: the replay holds the piece at <= 0 so that it stays unserved on unchanged inputs (the trace never
    # served it); wben keeps its true weight-pass benefit (w1g r116: social_ai tmp4e4#ea +28 read as "+1 benefit")
    return dict(ptr=None, label=lab, name=nm, kind=kind, prio=F.base_prio.get((q, lab), 0), benefit=min(0, ben), wben=ben,
                refs=sum(len(b['refs'].get(lab, ())) for b in F.tr['blocks'] if b['npass'] == q), key=0, reg=None,
                out='skip', avail=[], own={}, score={}, nb=[], split=None, npass=wl, wpass=q, num=None, mblocks=[], mrecs=[],
                lines=[(ln, 0) for ln in lines], synthetic=True)


def lift_parents(F, f, tr):
    """--lift-auto (w2l r125): for each image target the unchanged replay misses, the never-served piece of the same
    symbol in an earlier weight pass whose blocks cover the target's (the region piece a later re-split cut it from,
    e.g. draw_production _max_cell_index#55 over #b9) -> [(synthetic piece, register)]; only pieces with a positive
    weight-pass benefit (never reached: an order fact)"""
    tt = inverse.targets(f, tr)
    if not tt:
        return []
    tgt, _ = clean_targets(F, tt[0])
    reg, order = run(F, State())
    out, seen = [], set()
    for i, R in tgt.items():
        if R is None or reg.get(i) == R or F.q[i] is None:
            continue
        nm = F.S[i]['name']
        mine = F.label_range(F.S[i]['label'], F.q[i])
        if not mine:
            continue
        best = None
        for q in sorted(F.passes):
            if q >= F.q[i]:
                break
            for l in {l for b in F.passes[q] for l in list(b['R']) + list(b['L']) if l.split('#')[0] == nm}:
                if l in F.lab2i and F.q[F.lab2i[l]] == q:
                    continue   # served from this weight pass: not a never-reached piece
                if mine <= F.label_range(l, q):
                    best = (q, l)   # the latest such pass wins
        if best is None or best in seen:
            continue
        seen.add(best)
        p = unserved_piece(F, best[1], wpass=best[0])
        if p is not None and p['wben'] > 0:
            out.append((p, R))
    return out


def span_of(F, s):
    nums = sorted({b['num'] for b in F.passes[s.get('wpass', s['npass'])] if s['label'] in b['R'] or s['label'] in b['L']} - {65535})
    return 'b%d-b%d (%d)' % (nums[0], nums[-1], len(nums)) if nums else '-'


def cmd_solve(a):
    addr = int(a.addr, 16)
    COVER_FIXED[0] = bool(getattr(a, 'cover_fixed', False))
    f = None
    for unit, ad, g in truth.corpus_iter(a.corpus, False):
        if ad == addr:
            f = g
            break
    if f is None:
        sys.exit('deltasearch: %s not in the corpus (or exact)' % a.addr)
    (unit, sym), tr = load_fn(a.trace, f['sym'])
    F = passmodel.PFn(tr)
    LINE_OFF[0] = line_offset(f, tr)
    # targets on pieces the serve loop never reached (starved or displaced by a re-split): synthesize them from the
    # weight-pass block states, then rebuild the replay with them as unserved pieces (w4c r93)
    synth = []
    if getattr(a, 'lift_auto', False):
        for p, R in lift_parents(F, f, tr):
            if p['label'] not in F.lab2i and p['label'] not in {s['label'] for s in synth}:
                synth.append(p)
                a.target.append('%s=%s' % (p['label'], R))
    for k, x in enumerate(a.target):
        lab, r = x.split('=')
        if lab.startswith('@') or lab in F.lab2i:
            continue
        got = unserved_piece(F, lab)
        if got is None:
            sys.exit('deltasearch: no piece %s (not served, and no weight-pass block state carries it)' % lab)
        a.target[k] = '%s=%s' % (got['label'], r)
        if got['label'] not in F.lab2i and got['label'] not in {s['label'] for s in synth}:
            synth.append(got)
    if synth:
        tr = dict(tr, served=list(tr['served']) + synth)
        F = passmodel.PFn(tr)
        for i, s in enumerate(F.S):
            if s.get('synthetic'):
                # a register candidate over its weight-pass range: every register but ebp (its fixed exclusions are not
                # traced), in conflict with each served piece busy in those blocks (as the serve delta does)
                F.base[i] = synth_base(F, i)
                for j in range(len(F.S)):
                    if j != i and F.S[j]['reg'] and F.mb[j] & F.mb[i]:
                        F.conf[i].add(j)
                        F.conf[j].add(i)
        for s in synth:
            print('  target %s: not served in the trace; added as an unserved piece (weight pass %d, worklist %d, prio %d, '
                  'benefit %d%s, blocks %s)' % (s['label'], s['wpass'], s['npass'], s['prio'], s['wben'],
                  ' (> 0: never reached, an order fact)' if s['wben'] > 0 else '', span_of(F, s)))
    if a.avail:
        cs = cutgate.load(a.avail, F, LINE_OFF[0])
        # the demand route's candidates: live at a cut tuple but never in the serving order -> unserved pieces
        more = [p for p in (unserved_piece(F, l) for l in cutgate.demand_labels(F)) if p is not None and p['label'] not in F.lab2i]
        if more:
            synth_idx = [k for k, x in enumerate(F.S) if x.get('synthetic')]
            tr = dict(tr, served=list(F.S) + more)
            F = passmodel.PFn(tr)
            for k, x in enumerate(F.S):
                if x.get('synthetic'):
                    F.base[k] = synth_base(F, k)
                    for j in range(len(F.S)):
                        if j != k and F.S[j]['reg'] and F.mb[j] & F.mb[k]:
                            F.conf[k].add(j)
                            F.conf[j].add(k)
            cs = cutgate.load(a.avail, F, LINE_OFF[0])
            print('  demand-route candidates added as unserved pieces: %s' % ', '.join(p['label'] for p in more))
        print('  byte-pressure cuts (--avail): %d pieces, %d tuples' % (len(cs), sum(len(v) for v in cs.values())))
    tt = inverse.targets(f, tr)
    if not tt:
        sys.exit('deltasearch: no image targets')
    tgt, bad = clean_targets(F, tt[0])
    for x in a.target:
        lab, r = x.split('=')
        i = int(lab[1:]) if lab.startswith('@') else F.lab2i.get(lab)
        if i is None:
            sys.exit('deltasearch: no piece %s' % lab)
        tgt[i] = None if r in ('mem', 'none') else r   # =mem: the image keeps the piece out of registers (w7 r2)
        if tgt[i] is not None and F.base[i] is None:
            # an unserved piece of the serving order given a register target (w7b: on_left_click's strength-reduced
            # pointer, benefit 0): as a synthetic one, every register but ebp, in conflict with each served piece
            # busy in its blocks
            F.base[i] = synth_base(F, i)
            for j in range(len(F.S)):
                if j != i and F.S[j]['reg'] and F.mb[j] & F.mb[i]:
                    F.conf[i].add(j)
                    F.conf[j].add(i)
    res = search(F, tgt, a.beam, a.depth, a.budget)
    if getattr(F, 'cuts', None):
        reg, order = run(F, res['best'][1])
        pos = {j: p for p, j in enumerate(order)}
        extra = set(res['best'][1].serve)
        for i, cs in sorted(F.cuts.items()):
            for c in cs:
                cnt, dem, ap = cutgate.state_of(F, c, i, reg, pos, extra)
                if not ap:
                    print('  GATE %s: the cut at line %s (block %s, %s) no longer applies: count %s -> %s, demand %s -> %s of %s' % (
                        F.S[i]['label'], c.line, c.block, ','.join(sorted(c.regs)), c.count, cnt, c.demand, dem, c.nregs))
    print(report(F, tgt, res, '%s %s %s: fe rows %s; %d targets left out (replay misses them unchanged)' % (
        a.addr, unit, sym[:60], f['diff'], len(bad))))
    if a.json:
        json.dump(as_json(F, tgt, res), open(a.json, 'w'), indent=1)


def cmd_check(a):
    LINE_OFF[0] = a.line_offset
    (ua, sym), A = load_fn(a.before, a.sym)
    (ub, _), B = load_fn(a.after, sym)
    FA, FB = passmodel.PFn(A), passmodel.PFn(B)
    m = align(FA.S, FB.S, line_map(*a.src) if a.src else None)
    tgt = {i: FB.S[j]['reg'] for i, j in m.items() if FA.S[i]['reg'] and FB.S[j]['reg']}
    tgt, bad = clean_targets(FA, tgt)
    ch = {i for i in tgt if FA.S[i]['reg'] != tgt[i]}
    true = {}
    for i, j in m.items():
        sa, sb = FA.S[i], FB.S[j]
        if sb['prio'] != sa['prio']:
            true[('prio', i)] = sb['prio'] - sa['prio']
        if sa['benefit'] > 0 and sb['benefit'] <= 0:
            true[('drop', i)] = True
    # worklist moves, B's worklist numbers mapped onto A's through the aligned pieces (most common)
    pmap = collections.defaultdict(collections.Counter)
    for i, j in m.items():
        pmap[FB.S[j]['npass']][FA.S[i]['npass']] += 1
    pm = {pb: c.most_common(1)[0][0] for pb, c in pmap.items()}
    for i, j in m.items():
        p = pm[FB.S[j]['npass']]
        if p != FA.S[i]['npass']:
            true[('pass', i)] = p
    print('%s: %d aligned of %d / %d; %d targets (%d change register), %d left out' % (sym[:60], len(m), len(FA.S), len(FB.S), len(tgt), len(ch), len(bad)))
    print('  traced worklist moves: %s' % ', '.join('%s %d->%d' % (FA.S[k[1]]['label'], FA.S[k[1]]['npass'], v) for k, v in true.items() if k[0] == 'pass'))
    print('  traced input deltas: %d pieces change priority (largest: %s)' % (
        sum(1 for k in true if k[0] == 'prio'),
        ', '.join('%s %+d' % (FA.S[k[1]]['label'], v) for k, v in sorted(((k, v) for k, v in true.items() if k[0] == 'prio'), key=lambda kv: -abs(kv[1]))[:8])))
    res = search(FA, tgt, a.beam, a.depth, a.budget)
    print(report(FA, tgt, res, '  search on BEFORE with AFTER\'s registers:'))
    ag, st, reg, order, _ = res['best']
    hit = 0
    for kind, i, v in st.items():
        t = true.get((kind, i))
        if kind == 'pass':
            same = t is not None and (t > FA.S[i]['npass']) == (v > FA.S[i]['npass'])
        else:
            same = t is not None and (kind != 'prio' or (t > 0) == (v > 0))
        hit += same
        print('    found %s %s %s; traced %s%s' % (kind, FA.S[i]['label'], v, t, '  SAME DIRECTION' if same else ''))
    print('  found deltas on a piece the change really moved, in its direction: %d of %d' % (hit, st.cost()))
    if a.json:
        d = as_json(FA, tgt, res)
        d['true_hits'] = hit
        json.dump(d, open(a.json, 'w'), indent=1)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    sp = ap.add_subparsers(dest='cmd')
    s = sp.add_parser('solve')
    s.add_argument('trace')
    s.add_argument('corpus')
    s.add_argument('addr')
    c = sp.add_parser('check')
    c.add_argument('before')
    c.add_argument('after')
    c.add_argument('sym')
    c.add_argument('--line-offset', type=int, default=0, help='added to traced lines in the report (traces of some units carry '
                   'function-relative lines: the function\'s first line - 1; solve calibrates it on the listing)')
    c.add_argument('--src', nargs=2, metavar=('BEFORE.cpp', 'AFTER.cpp'), help='the two sources: map traced lines through their diff')
    s.add_argument('--avail', metavar='LOG', help='a kept availtrace log of the same source: model the byte-register pressure '
                   'cut and its gate (BACKEND 95.1, cutgate.py) instead of holding the cut registers fixed')
    s.add_argument('--cover-fixed', action='store_true', help='a never-served piece (a --target or serve delta) takes '
                   'the fixed exclusions of the smallest served piece covering its blocks, instead of every register but '
                   'ebp (sl r1)')
    s.add_argument('--lift-auto', action='store_true', help='synthesize the never-reached parent piece of each missed '
                   'target (a region piece a later re-split cut it from) and target it with the same register, so the '
                   'search can propose cross-worklist order deltas (lift; w2l r125)')
    s.add_argument('--target', action='append', default=[], metavar='LABEL=REG',
                   help='add a target the image votes cannot give (a constant the image keeps in a register): '
                        'LABEL is a label (name#id, served or not: a piece the serve loop never reached is taken from '
                        'the weight-pass block states), @index, NAME@LO-HI (the NAME# piece closest to blocks LO..HI) or '
                        'NAME@LLO-HI (closest to the blocks of source lines LO..HI); an unserved piece gets the serve delta; REG mem (or none): the image keeps the piece out of registers (w7)')
    for p in (s, c):
        p.add_argument('--beam', type=int, default=16)
        p.add_argument('--depth', type=int, default=8)
        p.add_argument('--budget', type=float, default=120.0, help='seconds')
        p.add_argument('--json')
    a = ap.parse_args()
    if a.cmd == 'solve':
        cmd_solve(a)
    elif a.cmd == 'check':
        cmd_check(a)
    else:
        ap.print_help()


if __name__ == '__main__':
    main()
