#!/usr/bin/env python3
"""cutgate.py: the byte-register pressure cut and its gate (BACKEND 95 / 95.1) inside passmodel's replay (w4c r93).

availtrace names every register the range analysis 0x159af cut from a piece ({eax ecx edx ebx} removed at a tuple
whose byte count reached 3), and logs the gate in front of the count (0x16151): demand against the register count
(equal = the split path, no cut), the piece live into the block, a byte-sized value present, then count == 3.
passmodel holds those exclusions fixed (a piece's base set), so deltasearch could only say `unfix` for them. Here a
cut is a condition on the replay instead:

  count'  = traced count - the byte-register holders counted at the tuple that the replay decides after the piece
            (or leaves unserved): a holder that is not yet decided does not make its register busy
  demand' = traced demand + the pieces the replay serves that the trace did not (serve deltas, synthetic targets)
            whose range covers the tuple's block: one more live candidate
  the cut applies while demand' < regs and count' >= 3 (the liveness and byte-value gates as traced)

`load(log, F, line_off)` reads a kept availtrace log (availtrace.py ... keeps <scratch>/trace/av_<unit>_<addr>.log;
`--keep`-less census runs delete it) and attaches the cuts to F (passmodel.PFn) by label. deltasearch's run() calls
`lifted()` after each replay and re-runs with the lifted registers restored until stable; `moves()` proposes the two
routes the image can take instead of `unfix`: the holder decided after the piece (prio / pass), or an unserved
candidate live at the tuple served (demand to 6)."""
import collections
import availtrace as AV

BYTE = ('eax', 'ecx', 'edx', 'ebx')


class Cut:
    __slots__ = ('regs', 'block', 'line', 'count', 'demand', 'nregs', 'holders', 'npass')

    def __init__(s, **k):
        for a in Cut.__slots__:
            setattr(s, a, k.get(a))

    def __repr__(s):
        return 'cut(L%s b%s count %s demand %s/%s holders %s regs %s)' % (s.line, s.block, s.count, s.demand, s.nregs,
                                                                         s.holders, ','.join(sorted(s.regs)))


def load(log, F, line_off=0):
    """-> {piece index: [Cut]}; also F.cuts"""
    m = AV.analyze(AV.events_of(log))
    gates = collections.defaultdict(list)
    for g in m.gates:
        gates[(g['label'], g['block'])].append(g)
    out = collections.defaultdict(list)
    for r in m.served:
        i = F.lab2i.get(r['label'])
        if i is None or r.get('avail') is None:
            continue
        by = {}
        for reg, c in (r.get('excluded') or {}).items():
            if c.get('kind') != 'pressure' or reg not in BYTE:
                continue
            k = (c.get('block'), c.get('line'))
            if k not in by:
                g = [x for x in gates.get((r['label'], c.get('block')), ()) if x['count'] >= 3 and x['gate'] == 'checked']
                g = g[0] if g else {}
                hold = [h for rr, h in (c.get('holders') or {}).items() if rr in BYTE and h and h != r['label']]
                by[k] = Cut(regs=set(), block=c.get('block'), line=(c.get('line') or 0) + line_off, count=g.get('count', 3),
                            demand=g.get('demand'), nregs=g.get('regs'), holders=[F.lab2i[h] for h in hold if h in F.lab2i],
                            npass=r.get('npass'))
            by[k].regs.add(reg)
        if by:
            out[i] = list(by.values())
    F.cuts = dict(out)
    return F.cuts


def state_of(F, c, i, reg, pos, extra_served):
    """(count', demand', applies) of cut c on piece i under a replay"""
    late = sum(1 for j in c.holders if not reg.get(j) or pos.get(j, 1 << 30) > pos.get(i, -1))
    cnt = c.count - late
    dem = c.demand
    # demand counts live register candidates at the tuple, whether or not they end up with a register
    more = sum(1 for j in extra_served if j != i and c.block in F.mb[j])
    if dem is not None:
        dem += more
    applies = cnt >= 3 and not (dem is not None and c.nregs is not None and dem >= c.nregs)
    return cnt, dem, applies


def lifted(F, reg, order, extra_served=()):
    """-> {i: set of registers whose every cut no longer applies}"""
    cuts = getattr(F, 'cuts', None)
    if not cuts:
        return {}
    pos = {j: p for p, j in enumerate(order)}
    out = {}
    for i, cs in cuts.items():
        keep = set()
        for c in cs:
            if state_of(F, c, i, reg, pos, extra_served)[2]:
                keep |= c.regs
        free = set().union(*(c.regs for c in cs)) - keep
        if free:
            out[i] = free
    return out


def moves(F, st, i, R, reg, order, eff, passof):
    """the routes around a cut that removed R from piece i: (kind, index, value) deltas"""
    out = set()
    S = F.S
    for c in getattr(F, 'cuts', {}).get(i, ()):
        if R not in c.regs:
            continue
        # (1) a counted byte holder decided after the piece: the piece first in the same worklist, or the holder later
        for j in c.holders:
            pi, pj = passof(F, st, i), passof(F, st, j)
            if pi == pj:
                need = eff(F, st, j) - eff(F, st, i) + (0 if S[i]['key'] > S[j]['key'] else 1)
                if need > 0:
                    out.add(('prio', i, need))
                    out.add(('prio', j, -need))
            elif pj < pi:
                out.add(('pass', i, pj))
                out.add(('pass', j, pi))
        # (2) one more live candidate at the tuple: an unserved piece whose weight-pass range covers the block
        if c.demand is not None and c.nregs is not None and c.nregs - c.demand <= 2:
            for j, t in enumerate(S):
                if j != i and not t['reg'] and j not in st.serve and F.q[j] is not None and \
                        c.block in F.label_range(t['label'], F.q[j]):
                    out.add(('serve', j, max(1, 1 - t['benefit'])))
    return out


def demand_labels(F, cap=8):
    """candidates live at a cut tuple's block in the weight-pass block states that the serving order never reached
    (not constants): the 'one more live candidate' the demand route needs; deltasearch adds them as unserved pieces"""
    out = []
    for i, cs in getattr(F, 'cuts', {}).items():
        for c in cs:
            qs = [q for q, bl in F.passes.items() if q <= (c.npass or 1 << 30) and any(b['num'] == c.block for b in bl)]
            if not qs:
                continue
            q = max(qs)
            labs = sorted({l for b in F.passes[q] if b['num'] == c.block for l in list(b['R']) + list(b['L'])
                           if l not in F.lab2i and not l.startswith('const')})
            for l in labs[:cap]:
                if l not in out:
                    out.append(l)
    return out
