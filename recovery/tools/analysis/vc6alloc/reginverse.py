#!/usr/bin/env python3
"""reginverse.py: the register analogue of slotmodel.py's inverse. For one function it finds the FIRST
colouring decision (in serving order) whose register differs from the image's, and the smallest change of the
priority terms (BACKEND 3.2 weights, 16 passes, 21 tie key) that would flip it, as source facts.

    uv run python reginverse.py UNIT 0xADDR [--src ALT.cpp] [--scratch S] [--lane N] [--min-votes 2] [--all] [--json OUT]
    uv run python reginverse.py UNIT 0xADDR [--src ALT.cpp] --resplit NAME [--resplit NAME2] [--log LOG]   re-split view (resplit.py, BACKEND 64)

S is a vc6trace scratch directory (build.sh S LANE; default .opensmacx/work/vc6trace/l<LANE>); the lane is
required, from --lane or VC6TRACE_LANE (no default: use your own lane). Steps:

  (a) image register per piece: vc6trace logs every reference of every candidate with its tuple (refs/refd
      hooks); the emission walk maps a tuple to our final offset, fe's alignment maps that to the image row.
      Where the two rows have the same shape (registers masked), the image register at the operand where ours
      has the piece's register is one vote. A piece's image register is the majority of its votes.
  (b) the serving order with priority, benefit, key, the registers available and the holders of the others
      (vc6trace's report), plus each piece's per-block weight terms (block multiplier A = n_b x loop factor;
      a referenced block adds A * sum of weights, a live-through block subtracts A).
  (c) the first served piece whose image register (by votes) differs from ours. If the image's register was
      held, the holder served before it is named with the margin (priority difference, +1 when the key
      tie-break goes the holder's way); the flip is either the piece gaining that margin or the holder losing
      it, expressed per block with its source lines: one more use in block b (weight 2) adds 2*A_b; dropping a
      live-through block b from the range saves A_b. If the image's register was free, the choice was the
      register score (preferences, neighbours): that is printed instead.

No replay of the colouring (the margins are exact for the first decision only; later decisions can move).
Exact functions report `exact`; pieces without enough votes are skipped (--min-votes).

  (e) cross-shape rows (r-w4 round 10): rows of equal mnemonic where one side has a register and the other a
      frame slot at the same operand. (A) ours register of a served piece, image memory; (B) ours frame symbol,
      image register. An (A) piece and a (B) symbol with the same register near each other are one decision
      the other way round: the image gave that register to the (B) symbol's web. Every web of that name is
      printed with its weight-pass priority and the margin against the (A) piece (the main vote skips these
      rows because their shapes differ: call_council's votes/faction_count case).

  (f) re-fold rows (r-w3 round 12, BACKEND 61): rows where one side keeps `mov R,[m]; OP R,R2` and the other
      uses `OP [m],R2` (or the reverse). Per row of ours: whether ours went through the load split, how the
      scheduler issued the load (alone or in a pair) and which re-fold check decided, and what the image's form
      needs (a load issued in a pair, or an IL temporary that never was a split load; or, the other way round,
      a split load issued alone)."""
import sys, os, re, json, argparse, collections, types, math
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '../../../..'))
sys.path.insert(0, os.path.join(HERE, '../vc6trace')); sys.path.insert(0, os.path.join(ROOT, 'recovery/tools'))
import vc6trace as T  # noqa: E402

MAIN = os.environ.get('OPENSMACX_MAIN', '/home/fran6co/code/OpenSMACX')


def default_scratch(lane):
    """The per-lane traced toolchain: <main>/.opensmacx/work/vc6trace/l<lane> (make it with build.sh <dir> <lane>)."""
    return os.path.join(MAIN, '.opensmacx/work/vc6trace', 'l%s' % lane)
REGS32 = {'eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp'}


def full(r): return T.FULL.get(r, r)


def shape(t): return T.REGRE.sub('R', t)


def trace(unit, addr, src, scratch):
    a = types.SimpleNamespace(file=None, unit=unit, func=addr, refs=False, sp3=False, flags='', src=src)
    work = scratch + '/trace'; os.makedirs(work, exist_ok=True)
    tag = 'ri_' + os.path.basename(unit).split('.')[0] + '_' + re.sub(r'\W', '', addr)[:24]
    import idsim, resplit
    extra = []
    for h in idsim.HOOKS + REFOLD_HOOKS + resplit.MARKER_HOOKS:
        n, rva, fl, ex = (h.split(' ', 3) + [''])[:4]; extra.append((n, int(rva, 16), fl, ex))
    text, stream, log = T.run_trace(a, scratch, work, src, tag, extra)
    return a, work, tag, text, log


# BACKEND 61: the load split (0x107336BB) query, the scheduler's issue groups (0x1073C05E, eax = instructions
# issued in this cycle; a group of 2+ clears flag 4 on its members), and the re-fold pass (0x1073F526): per
# candidate (esi = instruction, edi = the tuple before it) the check outcomes.
REFOLD_HOOKS = [
    'lsq 349d3 r ecx edx',
    'sch 3c05e - eax [[1079f248]+1c] [[1079f24c]+1c]',
    'rfo 3f6c9 - esi edi [esi+4] [esi+9] [edi+4] [edi+9]',
    'rfg 3f710 - eax esi edi', 'rfh 3f728 - eax esi edi', 'rfi 3f73a - eax [ebx+1c] esi edi',
    'rfd 3f765 - eax esi edi', 'rfa 3f640 - esi edi', 'rfb 3f69f - esi edi', 'rfx 3f6a6 - esi edi',
]


def refold_events(log):
    """-> (candidates {instruction tuple: dict}, issue groups {tuple: (cycle, n, partner)}, split set)"""
    H = lambda v: int(v, 16) if v and v != '?' else 0
    cand = {}; cur = None; grp = {}; split = set(); cyc = 0
    for l in T.open_log(log):
        if not l.startswith('B ') and not l.startswith('R '): continue
        p = l.split()
        if len(p) < 3: continue
        d = dict(x.split('=', 1) for x in p[3:] if '=' in x)
        if p[0] == 'B' and p[1] == 'lsq': split.add(H(d.get('ebp')))
        elif p[1] == 'sch':
            n = H(d.get('eax')); a, b = H(d.get('[[1079f248]+1c]')), H(d.get('[[1079f24c]+1c]')); cyc += 1
            if n >= 1: grp.setdefault(a, (cyc, n, b if n > 1 else 0))
            if n >= 2: grp.setdefault(b, (cyc, n, a))
        elif p[1] == 'rfo':
            cur = dict(t=H(d['esi']), fl=H(d['[esi+9]']) & 0xff, ld=H(d['edi']), ldop=H(d['[edi+4]']), ldfl=H(d['[edi+9]']) & 0xff, ev={}); cand[cur['t']] = cur
        elif cur is not None and p[1].startswith('rf'):
            cur['ev'][p[1]] = d
    return cand, grp, split


def refold_verdict(c):
    ev = c['ev']
    if not (c['fl'] & 1 and c['fl'] & 4): return 'not a candidate (instruction flag 4 clear: no split here, or the scheduler paired the instruction)'
    if 'rfx' in ev: return 'converted to cmp [m],0' if 'rfb' in ev else 'folded'
    if 'rfg' not in ev: return 'kept: the tuple before is not a flagged split load (op %x, flags %x: an IL load, or the scheduler paired it)' % (c['ldop'], c['ldfl'])
    if ev['rfg'].get('eax') != '0': return 'kept: the instruction writes the register'
    if ev.get('rfh', {}).get('eax') == '0': return 'kept: the instruction does not read the register'
    if 'rfi' in ev and ev['rfi'].get('eax') != ev['rfi'].get('[ebx+1c]'): return 'kept: the instruction reads another piece of the register'
    if 'rfa' in ev: return 'kept: register read twice and the memory has a base/index'
    return 'kept: ?'


REG8 = r'(?:e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)'
FOLDOPS = ('test', 'cmp', 'and', 'or', 'xor', 'add', 'sub', 'adc', 'sbb')


def refold_rows(res, log, lines):
    """(f): pair `mov R,[m]; OP R,R2` on one side with `OP [m],R2` on the other within a diff hunk."""
    def kept(t, t2):
        mi, oi = ops(t); m2, o2 = ops(t2)
        if mi == 'mov' and len(oi) == 2 and re.fullmatch(REG8, oi[0]) and '[' in oi[1] and m2 in FOLDOPS and len(o2) == 2 \
                and oi[0] in o2 and all(re.fullmatch(REG8, x) for x in o2) and o2[0] != o2[1]:
            return m2, re.sub(REG8, 'R', oi[1])
    def folded(t):
        m, o = ops(t or '')
        if m in FOLDOPS and len(o) == 2 and sum('[' in x for x in o) == 1 and sum(bool(re.fullmatch(REG8, x)) for x in o) == 1:
            return m, re.sub(REG8, 'R', next(x for x in o if '[' in x))
    rows = res['rows']; found = []
    for side, other in ((1, 2), (2, 1)):
        idx = [i for i, r in enumerate(rows) if r[side]]
        for n in range(len(idx) - 1):
            i, j = idx[n], idx[n + 1]
            if rows[i][0] == '  ' and rows[j][0] == '  ': continue
            k = kept(rows[i][side][1], rows[j][side][1])
            if not k: continue
            for q in range(max(0, i - 3), min(len(rows), i + 5)):
                if rows[q][0] != '  ' and rows[q][other] and folded(rows[q][other][1]) == k:
                    found.append((side, i, j, q)); break
    if not found: return []
    cand, grp, split = refold_events(log)
    tmap = T.report.tmap; byoff = {w['off']: t for t, w in tmap.items() if w.get('off') is not None}
    out = []
    print('re-fold rows (BACKEND 61; image keeps a load where ours folds it, or the reverse):')
    for side, i, j, q in found:
        if side == 1:   # image keeps, ours folds: our instruction row q
            off = rows[q][2][0]; t = byoff.get(off); c = cand.get(t)
            g = grp.get(t)
            print('  %x L%s image `%s; %s`, ours `%s`' % (off, lines.get(off, ('?',))[0], rows[i][1][1], rows[j][1][1], rows[q][2][1]))
            print('    ours: %s; %s' % (refold_verdict(c) if c else 'no re-fold candidate record',
                  'the split load before it issued alone' if c and grp.get(c['ld'], (0, 1))[1] == 1 else 'scheduler group of the load: %s' % ((grp.get(c['ld']) if c else '?'),)))
            print('    the image needs the load to survive: an IL temporary (no split; e.g. the value already in a temporary at')
            print('    that point), or the split load issued in a pair (a free 2nd instruction it can pair with, not depending')
            print('    on it), or the instruction itself issued in a pair (flag 4 cleared on the instruction).')
            out.append(dict(off=off, kind='image keeps', verdict=refold_verdict(c) if c else None))
        else:           # ours keeps, image folds: our load row i, instruction row j
            off = rows[j][2][0]; t = byoff.get(off); c = cand.get(t)
            ld = byoff.get(rows[i][2][0]); g = grp.get(ld)
            print('  %x L%s ours `%s; %s`, image `%s`' % (off, lines.get(off, ('?',))[0], rows[i][2][1], rows[j][2][1], rows[q][1][1]))
            print('    ours: %s; load %s; scheduler: %s' % (refold_verdict(c) if c else 'not a re-fold candidate (no flagged split before it)',
                  'split at this instruction' if t in split else 'an IL temporary or a split elsewhere',
                  ('issued in a pair (cycle %d) -> flag 4 cleared' % g[0]) if g and g[1] > 1 else 'issued alone'))
            print('    the image needs: a split load (memory operand in the IL instruction) issued alone, adjacent to it')
            out.append(dict(off=off, kind='ours keeps', verdict=refold_verdict(c) if c else None))
    return out


def weights(text):
    """label -> list of (pass, block, ptr, A, kind, value) from the weight-pass section of the report"""
    out = collections.defaultdict(list); npass = 0; blk = None
    for l in text.splitlines():
        m = re.match(r'== register class \d+: weight pass (\d+)', l.strip())
        if m: npass = int(m.group(1)); continue
        m = re.match(r' block (\d+) \(([0-9a-f]+)\) depth (\d+): n_b=(\d+) x factor (\d+)', l)
        if m: blk = (int(m.group(1)), m.group(2), int(m.group(3)), int(m.group(4)) * int(m.group(5))); continue
        m = re.match(r'    \+ (\S+)\s+priority (-?\d+) \+ (-?\d+)\*(-?\d+) = (-?\d+)( \(live in\))?', l)
        if m and blk: out[m.group(1)].append((npass, blk[0], blk[1], int(m.group(3)), 'ref', int(m.group(3)) * int(m.group(4)))); continue
        m = re.match(r'    - (\S+)\s+priority (-?\d+) - (-?\d+) = (-?\d+)', l)
        if m and blk: out[m.group(1)].append((npass, blk[0], blk[1], int(m.group(3)), 'thru', -int(m.group(3))))
    return out


def refs_and_blocks(log):
    """candidate ptr -> set of tuples it references; block ptr -> tuples referenced in it (any candidate)"""
    ev = T.parse(log); by = collections.defaultdict(set); blk = collections.defaultdict(set); pend = []
    for name, v in ev:
        if name in ('refd', 'refs'):
            c = T.Cand(v[3:]); by[c.ptr].add(v[1]); pend.append(v[1])
        elif name == 'blk':
            if v[0] is not None: blk['%x' % v[0]].update(pend)
            pend = []
    return by, blk


ALLREGS = ['eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp']


def scores_of(s_):
    import struct
    sc = s_.get('score')
    b = bytes.fromhex(sc.replace(' ', '')) if isinstance(sc, str) else b''
    vals = struct.unpack('<%di' % (len(b) // 4), b) if b else ()
    return {T.REGS[r]: vals[r] for r in T.ORDER if r < len(vals)}


def holders_of(s_):
    """register -> names of pieces that held it over this piece's range (statement and block level)"""
    h = collections.defaultdict(set)
    for r, ns in s_.get('sconf', {}).items(): h[r].update(ns)
    for part in (s_.get('blocked') or '').split('; '):
        if ':' not in part: continue
        r, rest = part.split(':', 1)
        h[r.strip()].update(re.findall(r'(\S+) \(blocks', rest))
    return h


def blockers_of(s_):
    """register -> names of pieces that held it in a block of this piece's range (the `blocked` field only).
    A statement-level conflict alone (sconf) does not take the register: over give_hints, battle_fight and
    prodpicker 603 of 607 sconf-only holders left their register in the trace's `avail` (w1 r87)."""
    h = collections.defaultdict(set)
    for part in (s_.get('blocked') or '').split('; '):
        if ':' not in part: continue
        r, rest = part.split(':', 1)
        h[r.strip()].update(re.findall(r'(\S+) \(blocks', rest))
    return h


def guard_terms(s_):
    """the last-register guard terms in a piece's recorded score: [(neighbour, register, benefit)] from its
    `nb` notes ("N has only R +100*b")"""
    out = []
    for t in s_.get('nb') or ():
        m = re.match(r'(\S+) has only (\w+) \+100\*(-?\d+)', t)
        if m: out.append((m.group(1), m.group(2), int(m.group(3))))
    return out


def replay(served, npass, deltas, dben=None):
    """re-serve one weight pass with priorities changed by deltas {name: +n}: order by (priority, key), each piece
    takes the available register with the lowest recorded score (tie: eax ecx edx esi edi ebx ebp), where
    available = the registers it had, plus those whose recorded holders are not (yet) holding them in the replay,
    minus those held by an overlapping piece already given them in the replay. Registers that were unavailable
    without a recorded holder (calls, fixed registers) stay unavailable. Scores are the recorded ones except for
    the last-register guard (below): the replay reads the immediate cascade of one pass, not the whole allocation.

    dben {name: +n} changes benefits (the unscaled weight sum, BACKEND 3.2; a use is +2 at loop weight 1).
    A served piece whose benefit drops to <= 0 is not served (README "not served when benefit <= 0", 42,793 of
    42,793): it gets None and holds no register. Its guard term (+100 x benefit on the one register it had left,
    BACKEND 5442) leaves the scores of the pieces that recorded it, and a changed benefit rescales that term.
    A piece the trace left unserved (benefit <= 0) that a delta makes positive is reported as '?': the trace
    did not record its available registers or scores (w1 r91)."""
    dben = dben or {}
    ps = npass if isinstance(npass, (set, frozenset)) else {npass}
    P = [s_ for s_ in served if s_['npass'] in ps and s_['out'] in ALLREGS]
    ben = {s_['name']: (s_['c'].benefit or 0) for s_ in served}
    cut = {n for n in dben if n in ben and ben[n] > 0 and ben[n] + dben[n] <= 0}
    ov = collections.defaultdict(set)
    for s_ in P:
        # overlap = a block-level holder (blockers_of); statement-level sconf holders do not take the register
        # (w1 r87: with sconf the unmodified replay reproduced 199 of give_hints' 243 pieces and 587 of
        # battle_fight's 698; with `blocked` only, all of them)
        for r, ns in blockers_of(s_).items():
            for n in ns: ov[s_['name']].add(n); ov[n].add(s_['name'])
    fixed = {}; inP = {s_['name'] for s_ in P}
    for s_ in P:
        # a register stays unavailable unless every recorded holder of it is a piece of the replay
        av = set(s_.get('avail', '').split()); hs = holders_of(s_)   # every recorded holder (sconf too) frees on replay
        fixed[s_['name']] = {r for r in ALLREGS if r not in av and not (hs.get(r) and hs[r] <= inP)}
    order = sorted(P, key=lambda s_: (-(s_['c'].prio + deltas.get(s_['name'], 0)), -(s_['c'].key or 0)))
    got = {}
    for s_ in order:
        if s_['name'] in cut: got[s_['name']] = None; continue
        taken = {got[n] for n in ov[s_['name']] if n in got}
        av = [r for r in ALLREGS if r not in taken and r not in fixed[s_['name']]]
        if not av: got[s_['name']] = None; continue
        sc = dict(scores_of(s_))
        for n, r, b in guard_terms(s_):
            if n in dben and r in sc:
                sc[r] += -100 * b if n in cut else 100 * dben[n]
        got[s_['name']] = min(av, key=lambda r: (sc.get(r, 0), ALLREGS.index(r)))
    for n, d in dben.items():
        if n in ben and ben[n] <= 0 < ben[n] + d: got[n] = '?'
    return got


# ---- id-order ties (BACKEND 59) ------------------------------------------------------------------------------
REGBIT = {1: 'eax', 2: 'ecx', 4: 'edx', 8: 'ebx', 16: 'esp', 32: 'ebp', 64: 'esi', 128: 'edi'}
def id_ties(log):
    """Every batch of the colouring worklist with two or more entries of equal priority (> 0) and equal tie key.
    They leave the worklist in descending id. Returns (model, sid, ties); a tie = dict(prio, key, batch, members
    = [(ent, picked, reg)] in serving order)."""
    sys.path.insert(0, os.path.join(HERE, '../vc6trace')); import idsim
    m = idsim.Model(log)
    if not m.ents: return None, None, []
    sid, _ = m.replay()
    ev = idsim.events(log); cur = {}; gen = collections.Counter(); byk = {}
    for e in m.ents: gen[e.tid] += 1; byk[(e.tid, gen[e.tid])] = e
    gen = collections.Counter(); batches = collections.OrderedDict(); bno = 0; inrun = None; picked = set(); reg = {}
    for name, v in ev:
        if name == 'new': gen[v[0]] += 1; cur[v[0]] = byk.get((v[0], gen[v[0]]))
        elif name == 'ins':
            if inrun != v[4]: bno += 1; inrun = v[4]
            e = cur.get(v[0])
            if e is not None: batches.setdefault(bno, []).append((e, v[1], v[2]))
            continue
        elif name == 'pick':
            e = cur.get(v[0])
            if e is not None: picked.add(e.idx)
        elif name == 'asg':
            e = cur.get(v[0])
            if e is not None and v[1]: reg[e.idx] = v[1]
        if name in ('new', 'del', 'pick', 'pass', 'resplit'): inrun = None
    ties = []
    for b, lst in batches.items():
        g = collections.defaultdict(list)
        for e, pr, k in lst: g[(pr, k)].append(e)
        for (pr, k), es in g.items():
            if len(es) < 2 or pr <= 0 or pr >= 1 << 31: continue
            es = sorted(set(es), key=lambda x: -x.tid)
            ties.append(dict(prio=pr, key=k, batch=b, members=[(x, x.idx in picked, reg.get(x.idx, 0)) for x in es]))
    return m, sid, ties

def id_label(m, e):
    if not hasattr(m, '_bysym'):
        m._bysym = {}
        for x in m.ents:
            if x.sym is not None and x.sym not in m._bysym and x.kind in ('const', 'addr') and x.key not in (-1, None): m._bysym[x.sym] = x
    b = m._bysym.get(e.sym)
    if b is not None and b is not e: return '%s#%x' % (b.label(), e.tid)
    return '%s#%x' % (e.label(), e.tid)

def id_provenance(m, e):
    """(stream index of e's creation, the creation run [ents], stack top-first before the run, the frees that
    pushed those ids [(stream index, ent, id)])"""
    st = []; run_start = None; prev = None
    for i, (op, tid, x) in enumerate(m.stream):
        if op == 'new' and (prev is None or prev[0] != 'new'): run_start = (i, [list(st)])
        if op == 'del': st.append((tid, i, x))
        else:
            if st and st[-1][0] == tid: st.pop()
        if op == 'new' and x is e:
            j = run_start[0]; k = j
            while k < len(m.stream) and m.stream[k][0] == 'new': k += 1
            return i, [m.stream[t][2] for t in range(j, k)], run_start[1][0][::-1]
        prev = (op, tid)
    return None

def explain_tie(m, a, b):
    """a must be served before b (a's id must exceed b's). Print where both ids come from and the local flips."""
    pa = id_provenance(m, a); pb = id_provenance(m, b)
    o = []
    if not pa or not pb: return ['    (creation not in the post-sweep stream: an id from the first numbering)']
    for nm, x, p in (('needs the larger id', a, pa), ('now larger', b, pb)):
        src = next(((i, y) for t, i, y in p[2] if t == x.tid), None) if False else None
        o.append('    %-24s %s created at stream %d in a run of %d (%s)' % (nm, id_label(m, x), p[0], len(p[1]), ' '.join(id_label(m, y) for y in p[1][:8])))
    if pa[1] is pb[1] or [y.idx for y in pa[1]] == [y.idx for y in pb[1]]:
        run = pa[1]; stack = pa[2]
        o.append('    same creation run; ids are popped from the free-id stack, top first (most recently freed first): %s' %
                 ' '.join('#%x(%s@%d)' % (t, id_label(m, y).split('#')[0][-18:], i) for t, i, y in stack[:min(len(run) + 3, 12)]))
        ia = [y.idx for y in run].index(a.idx); ib = [y.idx for y in run].index(b.idx)
        def sim(run_, stack_):
            ids = {}; st_ = [t for t, i, y in stack_]
            for y in run_: ids[y.idx] = st_.pop(0) if st_ else None
            return ids
        flips = []
        for k, y in enumerate(run[:max(ia, ib)]):
            if y.idx in (a.idx, b.idx): continue
            ids = sim([z for z in run if z is not y], stack)
            if ids.get(a.idx) and ids.get(b.idx) and ids[a.idx] > ids[b.idx]: flips.append('one piece fewer before them in the run (%s)' % id_label(m, y))
        for k, (t, i, y) in enumerate(stack[:max(ia, ib) + 1]):
            ids = sim(run, stack[:k] + stack[k + 1:])
            if ids.get(a.idx) and ids.get(b.idx) and ids[a.idx] > ids[b.idx]: flips.append('id #%x not free here (freed at stream %d by %s)' % (t, i, id_label(m, y)))
        o.append('    local flips (same events otherwise): ' + ('; '.join(flips) if flips else 'none'))
    return o

def report_ties(m, sid, ties, focus=()):
    out = []
    for t in ties:
        regd = [x for x in t['members'] if x[2]]
        if not regd: continue
        if len({x[0].sym for x in t['members']}) < 2: continue      # pieces of one symbol never compete
        first = t['members'][0]
        line = '  id-order tie: priority %d key %x (batch %d): %s' % (t['prio'], t['key'], t['batch'], ', '.join(
            '%s%s%s' % (id_label(m, x), ' served' if pk else ' not served', ' -> ' + T.REGS.get(r, 'reg%d' % r) if r else '') for x, pk, r in t['members']))
        out.append((t, line))
    return out


# ---- round-robin temporaries (BACKEND 4, 60) -----------------------------------------------------------------
RR3 = ['eax', 'ecx', 'edx']


def rr_outside(temps, rows):
    """Aligned uses of a traced scratch register outside the image's rotation.
    No cursor can imply these assignments. The image allocation path is unknown."""
    aligned = {c[0]: (o[1], c[1]) for k, o, c in rows if k == '!!' and o and c}
    for t in temps:
        reg = t.get('regn')
        if t.get('path') != 'round robin' or reg not in RR3 or t.get('off') not in aligned:
            continue
        image, ours = aligned[t['off']]
        if shape(image) != shape(ours):
            continue
        targets = {full(i) for i, r in zip(T.REGRE.findall(image), T.REGRE.findall(ours)) if full(r) == reg}
        if len(targets) == 1 and targets.isdisjoint(RR3):
            yield dict(off=t['off'], temp=t['id'], ours=reg, image=targets.pop(), busy=t.get('busy'))


def rr_check(temps, lines):
    """Replay the pointer: one cursor per function, reset to eax at the start, carried across blocks in the
    tuple walk; a round-robin pick leaves it on the register after the one taken; hint / first-fit picks and
    temporaries deleted later leave it alone / still count. Returns (violations, per-temp predicted rows)."""
    ptr = 0; bad = []; rows = []; blk = None
    for t in temps:
        p1 = t.get('ptr'); p2 = t.get('ptr2')
        if p1 is not None and p1 != ptr: bad.append(('pointer', t, RR3[ptr] if ptr < 3 else ptr, t.get('p1')))
        if t.get('path') == 'round robin':
            busy = set((t.get('busy') or '').split())
            pred = next((RR3[(ptr + k) % 3] for k in range(3) if RR3[(ptr + k) % 3] not in busy), None)
            rows.append((t, RR3[ptr] if ptr < 3 else ptr, pred))
            if pred != t.get('regn'): bad.append(('skip', t, pred, t.get('regn')))   # a conflict-set skip (a candidate is there)
        if p2 is not None: ptr = p2
        blk = t.get('blk')
    return bad, rows
NBRE = re.compile(r'(\S+) (has only|wants) (\w+) \+(?:100\*)?(\d+)')


def blocks_of(W, name, npass):
    """blocks (numbers) of a piece's range in the latest weight pass <= npass: referenced and live-through"""
    l = [x for x in W.get(name, []) if x[0] <= npass]
    if not l: return set()
    last = max(x[0] for x in l)
    return {x[1] for x in l if x[0] == last}


def score_explain(s, ours, img, served, W):
    """BACKEND 3.4 / 63: why the score picked `ours` over the free `img`. The score of a register is the sum of
    (a) +count for each undecided neighbour's copy preference for it, (b) +100 x benefit for each undecided
    neighbour (benefit > 0) left with that register only (the last-register guard), (c) -count for each own
    copy preference. The pick is the lowest score, ties in the order eax ecx edx esi edi ebx ebp. For each term
    that raises `img` (or lowers `ours`), print what removes it: a guard term goes when the neighbour is decided
    before this piece (its set emptied by a piece served earlier that takes `img` inside its range) or keeps a
    second register; a preference term goes with the copy behind it."""
    sc = scores_of(s); si, so = sc.get(img, 0), sc.get(ours, 0)
    before = ALLREGS.index(img) < ALLREGS.index(ours)
    need = (so - si) if before else (so - si - 1)  # img wins when score[img] <= need-adjusted score[ours]
    print('  score: %s=%d %s=%d (%s comes %s %s in the class order): %s needs its score lowered by %d, or %s raised by %d' % (
        img, si, ours, so, img, 'before' if before else 'after', ours, img, max(0, -need), ours, max(0, -need)))
    terms_img = []; terms_ours = []
    for m in NBRE.finditer(' ; '.join(s.get('nb', []))):
        n, kind, r, val = m.group(1), m.group(2), m.group(3), int(m.group(4))
        amt = 100 * val if kind == 'has only' else val
        if r == img: terms_img.append((n, kind, amt, val))
        if r == ours: terms_ours.append((n, kind, amt, val))
    own = dict(re.findall(r'(\w+):(-?\d+)', s.get('own', '') or ''))
    if img in own: print('    own copy preference for %s: -%s' % (img, own[img]))
    if ours in own: print('    own copy preference for %s: -%s (a copy to/from a piece in %s)' % (ours, own[ours], ours))
    res = []
    idx = {x['name']: i for i, x in enumerate(served)}; me = idx.get(s['name'], 0)
    for n, kind, amt, val in sorted(terms_img, key=lambda t: -t[2]):
        print('    %s %s %s: +%d on %s%s' % (n, kind, img, amt, img, '' if kind == 'wants' else ' (last-register guard, benefit %d)' % val))
        e = dict(neighbour=n, kind=kind, amount=amt, removers=[])
        if kind == 'has only':
            nb = blocks_of(W, n, s['npass'])
            # pieces served after this one in ours that take img inside the neighbour's range: served first, they
            # would empty its set (it is decided and drops out of the score)
            later = [h for h in served[me + 1:] if h['out'] == img and blocks_of(W, h['name'], h['npass']) & nb]
            mine = blocks_of(W, s['name'], s['npass'])
            for h in later[:4]:
                hb = blocks_of(W, h['name'], h['npass']); d = s['c'].prio - h['c'].prio + (1 if (h['c'].key or 0) < (s['c'].key or 0) else 0)
                clash = bool(hb & mine)
                print('      remover: %s (pass %d priority %d, %s, blocks shared with %s: %s) needs +%d priority over %s%s' % (
                    h['name'], h['npass'], h['c'].prio, h['out'], n, ' '.join('b%d' % b for b in sorted(hb & nb)[:6]), max(d, 0), s['name'],
                    '' if not clash else ' [but it overlaps %s too: %s would then be held, not free]' % (s['name'], img)))
                e['removers'].append(dict(name=h['name'], prio=h['c'].prio, need=max(d, 0), overlaps_piece=clash))
            if not later: print('      no piece served later takes %s inside %s\'s range: the guard goes only if %s keeps a second register or loses its benefit' % (img, n, n))
        res.append(e)
    for n, kind, amt, val in terms_ours:
        print('    %s %s %s: +%d on %s (lowers the image register\'s relative cost)' % (n, kind, ours, amt, ours))
    if not terms_img and not terms_ours and img not in own and ours not in own:
        print('    no score term on either register: the class order decided. The image needs one: an own copy preference for %s'
              ' (a copy between this piece and a piece already in %s), an undecided neighbour wanting %s (a copy to or from a'
              ' piece in %s, e.g. a call result or return value), or %s held over this range' % (img, img, ours, ours, ours))
    # pieces served after this one that take `ours` inside its range: served first, they hold it (the pick moves)
    mine = blocks_of(W, s['name'], s['npass'])
    hold = [h for h in served[me + 1:] if h['out'] == ours and blocks_of(W, h['name'], h['npass']) & mine]
    for h in hold[:4]:
        d = s['c'].prio - h['c'].prio + (1 if (h['c'].key or 0) < (s['c'].key or 0) else 0)
        print('    holder if served first: %s (pass %d priority %d, %s, shared blocks %s) needs +%d priority over %s' % (
            h['name'], h['npass'], h['c'].prio, h['out'], ' '.join('b%d' % b for b in sorted(blocks_of(W, h['name'], h['npass']) & mine)[:6]), max(d, 0), s['name']))
    return res


def later_margins(served, first, image, base):
    """Move the first mismatch behind each later miscoloured piece in its pass.
    Crossing only the first competitor can leave a three-register cycle unsolved.
    Equal keys retain trace order in replay, so require a strict drop in that case."""
    c = first['c']
    margins = set()
    for other in served:
        name = other['name']
        if other['npass'] != first['npass'] or name not in image or name not in base or image[name] == base[name]:
            continue
        h = other['c']
        drop = c.prio - h.prio + int((c.key or 0) >= (h.key or 0))
        if 0 < drop < c.prio:
            margins.add(drop)
    return sorted(margins)


def main():
    ap = argparse.ArgumentParser(); ap.add_argument('unit'); ap.add_argument('addr'); ap.add_argument('--src')
    ap.add_argument('--scratch', default=os.environ.get('REGINV_SCRATCH')); ap.add_argument('--lane', default=os.environ.get('VC6TRACE_LANE'))
    ap.add_argument('--min-votes', type=int, default=2); ap.add_argument('--all', action='store_true'); ap.add_argument('--json'); ap.add_argument('--region', help='LO-HI: list served pieces whose blocks (referenced or live-through) carry source lines in LO..HI'); ap.add_argument('--piece', action='append', default=[], help='regex: print every served piece whose name matches, with its terms'); ap.add_argument('--replay', action='append', default=[], metavar='PIECE=+N[/+B]', help='re-serve the pass of the first decision with PIECE\'s priority changed by N and its benefit by B (PIECE=/B: benefit only; a served piece at benefit <= 0 drops out) (repeatable)')
    ap.add_argument('--resplit', action='append', default=None, metavar='NAME', help='re-split view (resplit.py, BACKEND 64): pieces before/after each re-split of the webs whose label contains NAME (repeatable; "" = every web), then stop')
    ap.add_argument('--log', help='with --resplit: read this vc6trace log instead of tracing')
    ap.add_argument('--mem-bf2', action='store_true', help='image-memory test of bf2 (ov/mh): >= 70%% of a variable\'s voted rows reload one frame home (register copies followed), two distinct loads, one a reload; default: every row on one home')
    ap.add_argument('--follow', nargs=2, metavar=('TR.pkl', 'S2.pkl'), help='with --replay: follow each delta through the later passes (step2.Replay2: the trace before the earliest pass the delta touches, then step 2\'s own pass ends, cuts and carry-over) instead of re-serving one pass. TR.pkl: tracecorpus.py of the unit (same source), S2.pkl: step2.py trace of the function')
    a = ap.parse_args()
    if a.resplit is not None:
        import resplit
        want = [w for w in a.resplit if w]
        if a.log:
            print(resplit.view(a.log, want)); return
    # No shared default: a lane and a scratch belong to one worker (lanes are leased per worker).
    if not a.lane: sys.exit('reginverse: give --lane N or VC6TRACE_LANE (your own fe/tracer lane)')
    a.scratch = a.scratch or default_scratch(a.lane)
    if not any(os.path.isfile(os.path.join(a.scratch, q)) for q in ('vc6t/BIN/C2REAL.DLL', 'sp3/vc6t/BIN/C2REAL.DLL', 'vc5/vc5t/BIN/C2REAL.EXE')):
        sys.exit('reginverse: no traced toolchain in %s; make it with recovery/tools/analysis/vc6trace/build.sh %s %s, or give --scratch' % (a.scratch, a.scratch, a.lane))
    os.environ['VC6TRACE_LANE'] = a.lane
    os.chdir(ROOT)
    import fe
    from match_recovery.pe_coff import Coff
    ta, work, tag, text, log = trace(a.unit, a.addr, a.src, os.path.abspath(a.scratch))
    if a.resplit is not None:
        print(resplit.view(log, want)); return
    src = T.run_trace.src; sym = T.run_trace.name
    if os.environ.get('REGINV_DUMP'): open(os.environ['REGINV_DUMP'], 'w').write(text)
    res = fe.evaluate(Coff(open('%s/%s.obj' % (work, tag), 'rb').read()), open(src, errors='replace').read(), int(a.addr, 16))
    out = {'addr': a.addr, 'unit': a.unit}
    if 'error' in res: print('fe:', res['error']); return
    out['diff'] = res['diff']
    lines = T.listing_lines('%s/%s.asm' % (work, tag), sym)
    tmap = T.report.tmap; served = T.report.served
    if os.environ.get('REGINV_SERVED'):
        # offline replay work (w1 r87): the served pieces as the trace reported them
        import pickle
        pickle.dump(served, open(os.environ['REGINV_SERVED'], 'wb'))
    byoff = {}
    for k, o, c in res['rows']:
        if o and c: byoff[c[0]] = (o[1], c[1])
    by, blkt = refs_and_blocks(log)
    W = weights(text)
    # (a) votes
    verdicts = []
    for i, s in enumerate(served):
        r = s['out']
        if r not in REGS32: continue
        votes = collections.Counter(); where = []
        for t in by.get(s['c'].ptr, ()):
            w = tmap.get(t)
            if not w or w.get('off') is None or w['off'] not in byoff: continue
            it, ot = byoff[w['off']]
            if shape(it) != shape(ot): continue
            ri = [full(x) for x in T.REGRE.findall(it)]; ro = [full(x) for x in T.REGRE.findall(ot)]
            got = {ri[j] for j in range(min(len(ri), len(ro))) if ro[j] == r}
            if len(got) == 1:
                g = got.pop(); votes[g] += 1; where.append((w['off'], g))
        if not votes: continue
        img, n = votes.most_common(1)[0]
        verdicts.append(dict(i=i, s=s, ours=r, img=img, n=n, total=sum(votes.values()), votes=dict(votes), where=sorted(where)))
    out['pieces_voted'] = len(verdicts)
    # A named variable whose image registers are all reload temporaries (each voted image row is, or follows
    # within a few rows, `mov R, [ebp +- X]` with R not written in between) lives in its frame home in the image:
    # its register votes say nothing about where the image served it (w6b r23: spot_all's `_i#39`, image
    # eax/esi only as reloads of [ebp-0x18] over L600-637). Such pieces are marked unserved-in-image and left
    # out of the disagreements and order inversions.
    seq = []; at = {}
    for k, o, c in res['rows']:
        if o:
            seq.append(o[1])
            if c: at[c[0]] = len(seq) - 1
    SLOT = r'dword ptr \[ebp [-+] 0x[0-9a-f]+\]'
    def home_of(off, g, j0=None, depth=0):
        """the frame slot the image register g at this row stands for: its latest write (searching back up to 40
        rows) is a load from [ebp +- X], or a definition stored to [ebp +- X] within the next 4 rows; else None"""
        j = at.get(off) if j0 is None else j0
        if j is None: return None
        for k in range(j, max(-1, j - 40), -1):
            t = seq[k].strip()
            m = re.match(r'^(\w+) %s(?:,|$)' % g, t)
            if not m or m.group(1) in ('cmp', 'test', 'push'): continue
            ld = re.match(r'^mov %s, (%s)$' % (g, SLOT), t)
            if ld: return ld.group(1), k, True
            cp = re.match(r'^mov %s, (e[abcd]x|e[sd]i)$' % g, t)
            if cp and a.mem_bf2 and depth < 3: return home_of(None, cp.group(1), k - 1, depth + 1)  # bf2: follow copies
            for t2 in seq[k + 1:k + 5]:
                st = re.match(r'^mov (%s), %s$' % (SLOT, g), t2.strip())
                if st: return st.group(1), k, False
            return None
        return None
    for v in verdicts:
        hs = [home_of(o, g) for o, g in v['where']]
        homes = {h[0] if h else None for h in hs}
        # a piece served in a register whose one definition is a load from its home looks the same: require the
        # image register to be (re)defined at least twice, at least once by a reload
        v['img_mem_strict'] = v['s']['name'].startswith('_') and len(homes) == 1 and None not in homes \
            and len({h[1] for h in hs}) >= 2 and any(h[2] for h in hs)
        c = collections.Counter(h[0] for h in hs if h)
        H, n = c.most_common(1)[0] if c else (None, 0)
        # bf2 (ov/mh): reload temporaries rotate registers, which hides a memory-kept variable from the strict test;
        # a variable whose image register equals ours on every row is reloaded the same way in both (not a disagreement)
        v['img_mem_bf2'] = v['s']['name'].startswith('_') and H is not None and n * 10 >= 7 * len(hs) \
            and len({h[1] for h in hs if h and h[0] == H}) >= 2 and any(h and h[0] == H and h[2] for h in hs)
        v['img_mem'] = v['img_mem_bf2'] if a.mem_bf2 else v['img_mem_strict']
        v['img_home'] = (H if a.mem_bf2 else next(iter(homes))) if v['img_mem'] else None
    out['image_memory'] = [v['s']['name'] for v in verdicts if v['img_mem']]
    # per voted piece, keyed like tracecorpus (name#id) and by serving index (passmodel predict, w1 r98)
    out['votes'] = [dict(i=v['i'], label=T.label(v['s']['c'], {}), name=v['s']['name'], ours=v['ours'], img=v['img'],
                         n=v['n'], total=v['total'], votes=v['votes'], img_mem=v['img_mem'], img_mem_strict=v['img_mem_strict'],
                         img_mem_bf2=v['img_mem_bf2'], img_home=v['img_home']) for v in verdicts]
    dis = [v for v in verdicts if v['img'] != v['ours'] and v['n'] >= a.min_votes and v['n'] * 2 > v['total'] and not v['img_mem']]
    out['disagree'] = len(dis)
    print('reginverse %s %s: fe diff %d; %d served pieces with image votes, %d disagree' % (a.unit, a.addr, res['diff'], len(verdicts), len(dis)))
    if out['image_memory']:
        print('unserved in the image (every image register is a reload of, or a store to, one frame home): %s' % ', '.join(
            ['%s [%s]' % (v['s']['name'], v['img_home'].split('[')[1].rstrip(']')) for v in verdicts if v['img_mem']][:12]))
    if res['exact']: print('exact'); out['exact'] = True
    def row(s_): c_ = s_['c']; return '%s pass %d priority %d benefit %d refs %d key %x -> %s [avail %s]' % (s_['name'], s_['npass'], c_.prio, c_.benefit, c_.refs, c_.key or 0, s_['out'], s_.get('avail', ''))
    def blines(ptr):
        ls = sorted({lines.get(tmap[t]['off'], ('?',))[0] for t in blkt.get(ptr, ()) if t in tmap and tmap[t].get('off') is not None} - {'?'}, key=lambda x: int(x) if str(x).isdigit() else 0)
        return ','.join(map(str, ls[:6])) or '-'
    def terms(label, cap=8):
        l = [x for x in W.get(label, [])]
        if not l: return ['      (no weight terms logged)'], [], []
        last = max(x[0] for x in l); l = [x for x in l if x[0] == last]
        refs = sorted([x for x in l if x[4] == 'ref'], key=lambda x: -x[3])[:cap]; thru = sorted([x for x in l if x[4] == 'thru'], key=lambda x: -x[3])[:cap]
        o = ['      weight pass %d: referenced blocks (A, value, lines): %s' % (last, '; '.join('b%d A%d %+d L%s' % (x[1], x[3], x[5], blines(x[2])) for x in refs) or '-'),
             '      live-through blocks (A, lines): %s' % ('; '.join('b%d A%d L%s' % (x[1], x[3], blines(x[2])) for x in thru) or '-')]
        return o, refs, thru
    if a.all:
        for v in verdicts:
            print('  %s %-30s ours %-4s image %-4s votes %s' % ('!!' if v in dis else '  ', v['s']['name'], v['ours'], v['img'], v['votes']))
    if a.region:
        lo_, hi_ = [int(x) for x in a.region.split('-')]
        def blk_lines(ptr):
            return {int(str(lines.get(tmap[t]['off'], ('?',))[0])) for t in blkt.get(ptr, ()) if t in tmap and tmap[t].get('off') is not None and str(lines.get(tmap[t]['off'], ('?',))[0]).isdigit()}
        for i_, s_ in enumerate(served):
            l = W.get(s_['name'], [])
            if not l: continue
            last = max(x[0] for x in l); l = [x for x in l if x[0] == last]
            hit = sorted({ln for x in l for ln in blk_lines(x[2]) if lo_ <= ln <= hi_})
            if hit:
                print('REGION #%d %s lines %s' % (i_, row(s_), ','.join(map(str, hit))))
    for pat in a.piece:
        vv = {id(v['s']): v for v in verdicts}
        for i_, s_ in enumerate(served):
            if not re.search(pat, s_['name']): continue
            v_ = vv.get(id(s_))
            print('PIECE #%d %s  image %s' % (i_, row(s_), v_['votes'] if v_ else '-'))
            print('    holders: %s' % '; '.join('%s: %s' % (r, ','.join(sorted(n))) for r, n in sorted(holders_of(s_).items())))
            for l_ in terms(s_['name'], 400)[0]: print(l_.replace('; ', '\n          '))
    # the first row whose registers differ (shape equal): whose is it?
    cands_at = collections.defaultdict(list)
    for s_ in served:
        for t in by.get(s_['c'].ptr, ()):
            w = tmap.get(t)
            if w and w.get('off') is not None: cands_at[w['off']].append(s_)
    temp_at = {t['off']: t for t in getattr(T.report, 'temps', []) if t.get('off') is not None}
    for k, o, c in res['rows']:
        if not (o and c) or k != '!!' or shape(o[1]) != shape(c[1]): continue
        ri = [full(x) for x in T.REGRE.findall(o[1])]; ro = [full(x) for x in T.REGRE.findall(c[1])]
        bad = sorted({ro[j] for j in range(min(len(ri), len(ro))) if ri[j] != ro[j]})
        own = [s_ for s_ in cands_at.get(c[0], []) if s_['out'] in bad]
        who = ', '.join('%s (%s)' % (s_['name'], s_['out']) for s_ in own) or ('regasg temporary t%x (%s)' % (temp_at[c[0]]['id'] or 0, temp_at[c[0]]['path']) if c[0] in temp_at else 'no candidate reference here (a temporary or an operand of a multi-instruction tuple)')
        print('first register row: %x L%s image "%s" | ours "%s" -> %s' % (c[0], lines.get(c[0], ('?',))[0], o[1], c[1], who))
        out['first_row'] = dict(off=c[0], img=o[1], ours=c[1], who=who, candidate=bool(own)); break
    # a shape difference (an extra copy, a reload, a spill store) before the first decision's rows usually means
    # the register reading is downstream of something the colouring does not decide (coalescing, CSE, a temp)
    first_shape_ours = next((c[0] for k, o, c in res['rows'] if k in ('!!', '!>') and c and (not o or shape(o[1]) != shape(c[1]))), None)
    if first_shape_ours is not None:
        print('first shape row (ours): %x L%s %s' % (first_shape_ours, lines.get(first_shape_ours, ('?',))[0], byoff.get(first_shape_ours, ('', ''))[1] or next((c[1] for k, o, c in res['rows'] if c and c[0] == first_shape_ours), '')))
        out['first_shape'] = first_shape_ours
    if not dis:
        print('no served piece disagrees with the image by votes'); out['first'] = None
    else:
        v = dis[0]; s = v['s']; img = v['img']
        print('FIRST differing decision (serving order #%d): %s' % (v['i'], row(s)))
        print('  image register %s (%d of %d votes; ours rows %s)' % (img, v['n'], v['total'], ' '.join('%x' % o for o, g in v['where'][:8])))
        for o, g in v['where'][:6]: print('    %4x L%-5s image %-34s | ours %s' % (o, lines.get(o, ('?',))[0], byoff[o][0], byoff[o][1]))
        f = dict(piece=s['name'], ours=v['ours'], img=img, prio=s['c'].prio, key=s['c'].key)
        if first_shape_ours is not None and first_shape_ours < v['where'][0][0]:
            print('  NOTE: a shape row precedes this decision (%x): an extra copy, reload or spill there can be the cause and this the consequence' % first_shape_ours)
            f['shape_first'] = True
        av = s.get('avail', '').split()
        # BACKEND 63.2: a named local with one def and one use is forwarded into its use (no candidate) unless
        # its def is a memory read and the use is a call argument or lies past a call. Such a piece that the
        # image colours like a scratch temporary is a candidate in ours only because of the local.
        loads = [byoff[o][1] for o, g in v['where'] if o in byoff]
        if s['c'].refs <= 2 and s['name'].startswith('_') and any('ptr [' in t and t.split()[0] == 'mov' for t in loads[:1]) \
                and any(t.split()[0] == 'push' for t in loads):
            print('  TEMP SIGNATURE: ours: candidate (named local, one memory-read def, one use as a call argument);'
                  ' image: %s, as a scratch temporary would be. Needs the read written at the argument (no local),'
                  ' or a def that is not a memory read (63.2)' % img)
            f['temp_signature'] = True
        if img in av:
            print('  %s was available: the register score chose %s (own preferences [%s]; scores via neighbours: %s)' % (img, v['ours'], s.get('own', ''), '; '.join(s.get('nb', [])[:6]) or 'none'))
            f['cause'] = 'score'
            f['score'] = score_explain(s, v['ours'], img, served, W)
            # the usual reading: in the image a piece served AFTER this one in ours took our register first (an
            # order inversion), so this piece found it held and scored the image's register lowest
            def ov(h): return s['name'] in ' '.join(h.get('sconf', {}).get(v['ours'], {})) or s['name'] in h.get('blocked', '')
            inv = sorted([w for w in dis if w['i'] > v['i'] and w['img'] == v['ours']], key=lambda w: (not ov(w['s']), w['i']))
            if inv and not ov(inv[0]['s']): print('  (no later piece that overlaps this one was given %s by the image: the score itself differs, or the overlap was not recorded)' % v['ours'])
            f['inversions'] = []
            for w in inv[:2]:
                h = w['s']; need = s['c'].prio - h['c'].prio + (1 if (h['c'].key or 0) < (s['c'].key or 0) else 0)
                print('  order inversion: %s (image %s, ours %s) is served later in ours: %s' % (h['name'], w['img'], w['ours'], row(h)))
                print('    margin: it needs +%d priority over this piece (or this piece -%d) to be served first and take %s' % (need, need, v['ours']))
                if h['npass'] != s['npass']: print('    (served in weight pass %d, this piece in pass %d: a re-split pass ended pass %d after the last piece above it)' % (h['npass'], s['npass'], s['npass']))
                if not ov(h): print('    (overlap with this piece not recorded: weak reading)')
                f['inversions'].append(dict(name=h['name'], prio=h['c'].prio, key=h['c'].key, need=need))
                for nm in (h['name'], s['name']):
                    to, refs, thru = terms(nm); print('    %s:' % nm); print('\n'.join(to))
                    if nm == h['name'] and refs: print('      -> %d more use(s) (weight 2) in b%d (A%d) would do it' % (math.ceil(need / (2.0 * refs[0][3])), refs[0][1], refs[0][3]))
                    if nm == s['name'] and thru: print('      -> or this piece stops before live-through blocks worth %d (largest b%d A%d)' % (need, thru[0][1], thru[0][3]))
        else:
            st = list(s.get('sconf', {}).get(img, {}))
            holders = [h for h in served[:v['i']] if h['out'] == img and h['name'] in st] or [h for h in served[:v['i']] if h['out'] == img and h['name'] in s.get('blocked', '')]
            print('  %s was held by: %s' % (img, ', '.join(st) or s.get('blocked', '') or 'a call / fixed register (no candidate)'))
            f['cause'] = 'held'; f['holders'] = []
            for h in holders[:3]:
                d = h['c'].prio - s['c'].prio; need = d + (0 if (s['c'].key or 0) > (h['c'].key or 0) else 1)
                print('  holder ' + row(h))
                print('    margin: %s needs +%d priority (or the holder -%d) to be served first' % (s['name'], need, need))
                f['holders'].append(dict(name=h['name'], prio=h['c'].prio, key=h['c'].key, need=need))
                to, refs, thru = terms(s['name'])
                print('    %s:' % s['name']); print('\n'.join(to))
                if refs: print('      -> %d more use(s) (weight 2) in its heaviest block b%d (A%d) would do it' % (math.ceil(need / (2.0 * refs[0][3])), refs[0][1], refs[0][3]))
                if thru: print('      -> or a range that ends before live-through blocks worth %d (largest b%d A%d)' % (need, thru[0][1], thru[0][3]))
                ho, hr, hth = terms(h['name'])
                print('    %s:' % h['name']); print('\n'.join(ho))
                if hth: print('      -> the holder loses %d if its range stops before live-through blocks of that weight (largest b%d A%d)' % (need, hth[0][1], hth[0][3]))
                if hr: print('      -> or it drops uses: each use in b%d is worth %d' % (hr[0][1], 2 * hr[0][3]))
        out['first'] = f
    # round robin (regasg): model check and the first temporary off
    temps_ = list(getattr(T.report, 'temps', []))
    if temps_:
        bad_, rows_rr = rr_check(temps_, lines)
        nrr = sum(1 for t in temps_ if t.get('path') == 'round robin')
        print('round robin: %d temporaries, %d round-robin picks; pointer carried across blocks: %s; skips over a busy-free register (conflict set): %d' % (
            len(temps_), nrr, 'yes' if not [b for b in bad_ if b[0] == 'pointer'] else 'NO (%d resets)' % len([b for b in bad_ if b[0] == 'pointer']), len([b for b in bad_ if b[0] == 'skip'])))
        rot_ = T.rotation(res['rows'], lines)
        outside = list(rr_outside(temps_, res['rows']))
        if outside:
            x = outside[0]
            print('round robin: alignments outside eax/ecx/edx: %d, first t%x at %x L%s: ours %s, image %s (trace busy mask: %s). Cursor changes alone cannot produce this register.' % (
                len(outside), x['temp'] or 0, x['off'], lines.get(x['off'], ('?',))[0], x['ours'], x['image'], x['busy'] or 'empty'))
        print('\n'.join(rot_) if rot_ else 'round robin: no divergence detected within eax/ecx/edx')
        out['rr'] = dict(outside=outside, n=len(temps_), picks=nrr, resets=len([b for b in bad_ if b[0] == 'pointer']), skips=len([b for b in bad_ if b[0] == 'skip']), first=next((l for l in rot_ if l.startswith('  first divergence')), None) if rot_ else None)
    # id-order ties (equal priority and tie key in one worklist batch: served in descending id)
    try:
        m_, sid_, ties_ = id_ties(log)
    except Exception as ex:
        m_, ties_ = None, []; print('  (id-order ties: %s)' % ex)
    out['id_ties'] = []
    if m_ is not None:
        rows_ = report_ties(m_, sid_, ties_)
        f_ = out.get('first') or {}
        names_ = set([f_.get('piece')] + [h['name'] for h in f_.get('holders', []) + f_.get('inversions', [])]) - {None}
        def tid_of(nm): return int(nm.rsplit('#', 1)[1].split('~')[0], 16) if nm and '#' in nm else None
        ftids = {tid_of(n) for n in names_}
        print('id-order ties among pieces that take a register: %d' % len(rows_))
        for t, line in rows_:
            mine = any(x.tid in ftids for x, pk, r in t['members']) and any(x.tid in ftids for x, pk, r in t['members'][1:])
            print(line + ('   <- the FIRST decision' if mine else ''))
            out['id_ties'].append(dict(prio=t['prio'], key=t['key'], first=mine, members=[(id_label(m_, x), pk, r) for x, pk, r in t['members']]))
            if mine or a.all:
                x0 = t['members'][0][0]
                for x1, pk, r in t['members'][1:]:
                    print('    needs %s served before %s, i.e. its id > #%x:' % (id_label(m_, x1), id_label(m_, x0), x0.tid))
                    print('\n'.join(explain_tie(m_, x1, x0)))
        if f_ and any(h.get('need', 9) <= 1 and h.get('prio') == f_.get('prio') and (h.get('key') or 0) == (f_.get('key') or 0) for h in f_.get('holders', []) + f_.get('inversions', [])):
            print('FIRST decision is an id-order tie (equal priority %d, equal key %x)' % (f_['prio'], f_.get('key') or 0)); f_['id_tie'] = True
    if a.replay or (dis and out.get('first')):
        f = out.get('first') or {}
        cands = []
        if a.replay:
            d_, b_ = {}, {}
            for x in a.replay:
                k, v = x.split('='); pv, _, bv = v.partition('/')
                if pv: d_[k] = int(pv)
                if bv: b_[k] = int(bv)
            cands.append((d_, b_))
        else:
            for h in f.get('holders', []): cands += [{f['piece']: h['need']}, {h['name']: -h['need']}]
            for h in f.get('inversions', []): cands += [{h['name']: h['need']}, {f['piece']: -h['need']}]
        npass = {dis[0]['s']['npass'] if dis else 1}
        cands = [c if isinstance(c, tuple) else (c, {}) for c in cands]
        for d, db in cands:
            for n in list(d) + list(db): npass |= {s_['npass'] for s_ in served if s_['name'] == n}
        img = {v['s']['name']: v['img'] for v in verdicts if v['s']['npass'] in npass and v['n'] * 2 > v['total']}
        base = {s_['name']: s_['out'] for s_ in served if s_['npass'] in npass}
        b0 = replay(served, npass, {})
        sane = sum(1 for n in b0 if b0[n] == base.get(n)); okb = sum(1 for n in img if b0.get(n) == img[n])
        print('replay of weight pass(es) %s (%d pieces; the unmodified replay reproduces %d of our registers; %d of %d voted pieces agree with the image in the unmodified replay)%s:' % ('+'.join(map(str, sorted(npass))), len(b0), sane, okb, len(img), '' if sane == len(b0) else ' [UNRELIABLE: the replay does not reproduce our own colouring]'))
        out['replays'] = []; out['replay_voted'] = len(img); out['replay_sane'] = (sane, len(b0)); out['replay_base_agree'] = okb
        trials = cands[:4]
        if not a.replay and sane == len(b0) and f.get('inversions'):
            first = dis[0]
            name = first['s']['name']
            best = okb
            extra = None
            for drop in later_margins(served[first['i'] + 1:], first['s'], img, b0):
                delta = {name: -drop}
                g = replay(served, npass, delta)
                agree = sum(g.get(n) == r for n, r in img.items())
                if agree > best and g.get(name) == first['img']:
                    best, extra = agree, delta
                    if best == len(img): break
            if extra and (extra, {}) not in trials:
                trials.append((extra, {}))
        for d, db in trials:
            g = replay(served, npass, d, db)
            ok = sum(1 for n in img if g.get(n) == img[n]); moved = sorted(n for n in g if g[n] != b0.get(n))
            print('  %-40s agree %d of %d (was %d); moved: %s' % (' '.join(['%s%+d' % kv for kv in d.items()] + ['%s benefit%+d' % kv for kv in db.items()]), ok, len(img), okb,
                  ', '.join('%s %s->%s%s' % (n, b0.get(n), g[n], '' if n not in img else (' (image %s)' % img[n])) for n in moved[:8]) or 'none'))
            out['replays'].append(dict(delta=d, dben=db, agree=ok, was=okb, moved=moved))
    if a.follow and a.replay:
        out['follow'] = follow(a, sym, verdicts)
    out['cross'] = cross_shape(res, cands_at, '%s/%s.asm' % (work, tag), sym, lines, W, served, row, a.min_votes)
    out['refold'] = refold_rows(res, log, lines)
    if a.json: json.dump(out, open(a.json, 'w'), indent=1, default=str)


FRAME = re.compile(r'(?:dword|word|byte) ptr \[ebp [-+] 0x[0-9a-f]+\]|(?:dword|word|byte) ptr \[ebp\]')
LFRAME = re.compile(r'(?:DWORD|WORD|BYTE) PTR (?:([-\d]+)\+)?(_?[A-Za-z_][\w]*)?(?:\$\d+)?(?:\+\d+)?\[ebp\]')


def follow(a, sym, verdicts):
    """--follow (sk r23): each --replay delta through every later pass with step2's stepping (Replay2), compared
    with the same stepping without the delta (the model's own drift from the trace cancels out). The no-delta
    stepping is checked against the trace first, from the first pass a delta touches: what it does not reproduce is
    listed, and a move of a piece the no-delta stepping already gets wrong is marked unreliable."""
    import pickle
    import step2, deltasearch as DS
    tr = pickle.load(open(a.follow[0], 'rb')); tr = tr.get(sym, tr) if 'served' not in tr else tr
    if 'served' not in tr: print('follow: %s not in %s' % (sym, a.follow[0])); return None
    s2 = pickle.load(open(a.follow[1], 'rb'))
    S = tr['served']
    if [x['label'] for x in S] != [x['name'] for x in s2['serves']]:
        print('follow: the tracecorpus and s2 serves differ (%d / %d): traces of different compiles' % (len(S), len(s2['serves']))); return None
    ix = {}
    for i, x in enumerate(S): ix.setdefault(x['label'], i)
    img = {v['s']['name']: v['img'] for v in verdicts if v['n'] * 2 > v['total']}
    rp = step2.Replay2(tr, s2); res = []
    for x in a.replay:
        k, v = x.split('='); pv, _, bv = v.partition('/')
        if k not in ix: print('follow: %s is not a served piece of the trace' % k); continue
        i = ix[k]; st = DS.State(prio={i: int(pv)} if pv else None)
        if bv: st = st.with_('serve', i, S[i]['benefit'] + int(bv)) if S[i]['benefit'] + int(bv) > 0 else st.with_('drop', i)
        P0 = rp.F.born[i]; i0 = rp.first.get(P0, 0)
        z = DS.State(); z.prio = {i: 0}   # no edit, but the same start as the delta (Replay2 starts at the touched piece's birth pass)
        b0, _ = rp(rp.F, z)
        g, _ = rp(rp.F, st)
        n = [j for j in range(i0, len(S)) if S[j]['reg']]
        bad = [j for j in n if b0.get(j) != S[j]['reg']]
        print('follow %s (from pass %d, trace index %d): the no-delta stepping reproduces %d of %d register serves%s' % (
            x, P0, i0, len(n) - len(bad), len(n), '' if not bad else ' (differs at %s)' % ', '.join(
                '%s P%d %s->%s' % (S[j]['label'], S[j]['npass'], S[j]['reg'], b0.get(j)) for j in bad[:6])))
        mv = [j for j in range(len(S)) if g.get(j) != b0.get(j)]
        ok0 = sum(1 for lb, r in img.items() if lb in ix and b0.get(ix[lb]) == r); ok1 = sum(1 for lb, r in img.items() if lb in ix and g.get(ix[lb]) == r)
        print('  image votes agree %d -> %d of %d; moved: %s' % (ok0, ok1, len(img), ', '.join('%s P%d %s->%s%s%s' % (
            S[j]['label'], S[j]['npass'], b0.get(j), g.get(j), '' if S[j]['label'] not in img else ' (image %s)' % img[S[j]['label']],
            ' [unreliable]' if j in bad else '') for j in mv[:12]) or 'none'))
        res.append(dict(delta=x, start=P0, base=(len(n) - len(bad), len(n)), agree=(ok0, ok1), moved=[S[j]['label'] for j in mv]))
    return res


def ops(t):
    m, _, r = t.strip().partition(' ')
    return m, [x.strip() for x in r.split(',')] if r.strip() else []


def cross_shape(res, cands_at, asm, sym, lines, W, served, row, min_votes):
    """Rows of equal mnemonic where one side names a register and the other a frame slot at the same operand:
    (A) ours register R of a served piece, image memory -> the image left that piece's value in its home there;
    (B) ours frame symbol, image register R -> the image kept that symbol's value in R there.
    A piece of class A and a symbol of class B with the same register are one decision the other way round:
    the image gave R to B's web, ours to A's piece. Votes on rows of different shape, which the main vote skips."""
    ltext = {}; T.listing_lines(asm, sym, ltext)
    A = collections.defaultdict(list); B = collections.defaultdict(list)
    for k, o, c in res['rows']:
        if k != '!!' or not (o and c): continue
        mi, oi = ops(o[1]); mc, oc = ops(c[1])
        if mi != mc or len(oi) != len(oc): continue
        lo = ops(ltext.get(c[0], ''))[1]
        for j in range(len(oi)):
            ri = full(oi[j]) if oi[j] in T.FULL or oi[j] in REGS32 else None
            rc = full(oc[j]) if oc[j] in T.FULL or oc[j] in REGS32 else None
            if rc and FRAME.fullmatch(oi[j]):
                for s_ in cands_at.get(c[0], []):
                    if s_['out'] == rc: A[(s_['name'], rc)].append((c[0], oi[j]))
            elif ri and FRAME.fullmatch(oc[j]):
                m = LFRAME.search(lo[j]) if j < len(lo) else None
                nm = (m.group(2) or ('frame %s' % m.group(1))) if m else oc[j]
                B[(nm, ri)].append((c[0], oc[j]))
    if not A and not B:
        return []
    print('cross-shape rows (register on one side, frame slot on the other; not counted in the votes above):')
    for (n, r), w in sorted(A.items(), key=lambda x: x[1][0][0]):
        print('  (A) %-26s ours %-4s image memory at %d rows (%s), e.g. %x L%s' % (n, r, len(w), sorted({x[1] for x in w})[0], w[0][0], lines.get(w[0][0], ('?',))[0]))
    for (n, r), w in sorted(B.items(), key=lambda x: x[1][0][0]):
        print('  (B) %-26s ours memory, image %-4s at %d rows, e.g. %x L%s' % (n, r, len(w), w[0][0], lines.get(w[0][0], ('?',))[0]))

    def prio1(label):
        l = W.get(label, [])
        if not l: return None
        p = min(x[0] for x in l); return sum(x[5] for x in l if x[0] == p), p
    pairs = []
    for (pa, r), wa in A.items():
        for (sb, rb), wb in B.items():
            if rb != r: continue
            near = min(abs(x[0] - y[0]) for x in wa for y in wb)
            if near > 0x200: continue
            sp = next(s_ for s_ in served if s_['name'] == pa)
            webs = sorted((lab, prio1(lab)) for lab in W if lab.split('#')[0] == sb and prio1(lab))
            print('  decision: the image gives %s to %s where ours gives it to %s' % (r, sb, row(sp)))
            for lab, (p, ps) in webs:
                need = sp['c'].prio - p
                print('    web %-18s weight pass %d priority %d -> needs %+d (or %s %+d; equal priority goes by the tie key)' % (lab, ps, p, need + 1, pa, -(need + 1)))
            pairs.append(dict(piece=pa, reg=r, sym=sb, prio=sp['c'].prio, webs=[(lab, p) for lab, (p, ps) in webs],
                              rows_piece=len(wa), rows_sym=len(wb)))  # (A) rows of the piece, (B) rows of the symbol
    return pairs


if __name__ == '__main__':
    main()
