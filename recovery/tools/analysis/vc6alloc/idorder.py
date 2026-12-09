#!/usr/bin/env python3
"""idorder.py: piece-id order facts (census gap G14) from one trace: replay the free-id stack, find what gives the
image's load order, and say what in the source that is (id2 r75, BACKEND "id2").

  uv run python idorder.py trace <scratch> <unit> <0xADDR> [--src ALT.cpp] [--tag T]   (lane VC6TRACE_LANE)
  uv run python idorder.py groups  <log> [--all]           edge-reload groups (load order = ascending id)
  uv run python idorder.py lineage <log> --want 'A<B[<C]'   each target's generations, the decisive re-split, the stack
  uv run python idorder.py screen  <unit> <0xADDR> --deck D.py --want 'A<B' --scratch S --lanes 6-14 --out DIR
                                                            trace + fe (FE_SLIM=0) every variant of a deck (V = {key: [(old, new)]},
                                                            al's format): rows, and whether the traced ids give the wanted order
  uv run python idorder.py solve   <log> --want 'A<B' [--top N] [--pairs] [--src FILE] [--grid G] [--exhaustive] [--budget S]
                                                            single (and with --pairs two) replay interventions that give
                                                            the wanted order, cheapest first, mapped to the source.
                                                            The decl / pre-move families (one moved web, every target
                                                            position: 3.2 million on enemy_move, which exhausted memory
                                                            as a list) are streamed and scanned at G positions per web
                                                            (default 24), bisected where neighbours differ; --exhaustive
                                                            replays every position, --budget stops and reports

Facts replayed (idsim.py, BACKEND 59, 85, 102.30, 108.2, 139.11/14): constants and addresses take ids 1.. in order
of first appearance and the sweep deletes the single-use ones; every later deletion pushes its id on a LIFO free list
and every creation pops it (else a fresh id); the pieces of one re-split are created in ascending parent id. An edge
reload group (one join block's loads from one predecessor) is emitted in ascending piece id (reloadmodel R1).

`--want` names pieces as they appear in `groups` (`_this#17`, `tmp350#24`, `const 0#1`; the `#id` is the trace's id
and may be left out when the name is unique among the groups). `A<B` means A is loaded before B, i.e. id(A) < id(B),
in every group that holds both.

Interventions (each one full replay; cost = pairs of other group members whose order flips):
  extra +n @k   n more webs deleted just before the run at script position k (n extra temporaries that die there)
  extra -n @k   n more records created before the run (n webs that stay alive, or n fewer deletions)
  skip E        E and its pieces absent (a temporary / web that the source does not make)
  alias P       piece P not split off its parent in that re-split (the parent keeps living)
  key P > Q     piece P created after Q in its re-split (its parent's id above Q's parent's)
  pre ...       first-appearance order of the constants/addresses: drop a single-use one, add one (value mod 64),
                or move a kept one (e.g. const 0 after const 16)
Each is mapped back to the trace's source lines (refd/refs line hooks) and passes. This is a screen: a source change
must realise the intervention and nothing else; confirm with fe (FE_SLIM=0).
"""
import sys, os, re, argparse, collections, itertools, types
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(H) + '/vc6trace')
import idsim as IS

KIND = {3: 'tmp', 4: 'local', 5: 'param'}
CALLERS = {0x243f3: 're-split (RTM 0x243f3)', 0x3f163: 're-split (SP3 0x3f163)', 0x24be0: 'piece (0x24be0, tuple order)',
           0x24b15: 'piece (0x24b15, tuple order)', 0x23c90: 'deleter 0x23c90', 0x158be: 'drop 0x158be', 0x1708a: 'serving drop 0x1708a'}


def take(a):
    """idsim's hooks plus the source line of every reference (tuple+0x10 = line - 1, tracecorpus)."""
    import vc6trace as VT
    VT.HOOKS = [(n, rva, fl, ex + ' [[esp+14]+10]' if n in ('refd', 'refs') else ex) for n, rva, fl, ex in VT.HOOKS]
    extra = [(h.split(' ', 3)[0], int(h.split(' ', 3)[1], 16), h.split(' ', 3)[2], h.split(' ', 3)[3]) for h in IS.HOOKS]
    S = os.path.abspath(a.scratch); work = S + '/trace'; os.makedirs(work, exist_ok=True)
    tag = a.tag or ('ido_' + re.sub(r'\W', '', a.func)[-12:])
    ns = types.SimpleNamespace(file=None, unit=a.unit, func=a.func, flags='/Og /Ot /Gs /Gy /Ob2 /Oy- /Z7', sp3=False, vc5=False, refs=False)
    VT.run_trace(ns, S, work, a.src, tag, extra)
    print(os.path.join(work, tag + '.log'))


class Trace:
    def __init__(s, log, src=None):
        s.m = IS.Model(log)
        s.src = src
        s.meta(log)
        s.base_sid, s.base_sig = s.replay()
        s.pos = {}                                   # entity idx -> script position of its creation / deletion
        for k, (op, e, c) in enumerate(s.m.script):
            s.pos[(op, e.idx)] = k
        s.groups = s.reload_groups()

    def meta(s, log):
        """symbol numbers, passes and source lines per entity, from the raw log (same event order as idsim.Model)."""
        ents = s.m.ents; i = 0; cur = {}; npass = 0
        for e in ents: e.symno = None; e.skind = None; e.cpass = None; e.dpass = None; e.dcaller = None; e.lines = collections.Counter()
        rx = re.compile(r' (\S+?)=([0-9a-f?]+)(?:"([^"]*)")?')
        s.line0 = 0                                  # the hook's line counts from the function's first line (listing)
        fn = None
        for l in open(log, errors='replace'):
            if l.startswith('B fn '): fn = re.search(r'"([^"]*)"', l); fn = fn.group(1) if fn else None; break
        asm = log[:-4] + '.asm'
        if fn and os.path.exists(asm):
            inproc = False
            for l in open(asm, errors='replace'):
                if l.startswith(fn + '\t') or l.startswith(fn + ' '): inproc = 'PROC' in l
                elif inproc:
                    m = re.match(r'; (\d+)\s+:', l)
                    if m: s.line0 = int(m.group(1)) - 1; break
        for l in open(log, errors='replace'):
            if not l.startswith('B '): continue
            nm = l.split(' ', 2)[1]
            if nm == 'class': npass += 1; continue
            if nm not in ('inew', 'idel', 'refd', 'refs'): continue
            rest = l.split(' esp=', 1)[1].split(' ', 1)
            v = [None if m.group(2) == '?' else (m.group(3) if m.group(3) is not None else int(m.group(2), 16)) for m in rx.finditer(' ' + (rest[1] if len(rest) > 1 else ''))]
            if nm == 'inew':
                if i >= len(ents): continue
                e = ents[i]; i += 1; cur[v[0]] = e
                e.skind = (v[3] or 0) & 0xff; e.symno = v[5]; e.cpass = npass
            elif nm == 'idel':
                e = cur.pop(v[0], None)
                if e is not None: e.dpass = npass; e.dcaller = v[2]
            else:
                if len(v) < 17: continue
                e = cur.get(v[14]); ln = v[16]
                if e is not None and isinstance(ln, int) and ln < 1 << 20: e.lines[(ln + s.line0, nm == 'refd')] += 1

    def name(s, e, sid=None):
        if e.kind == 'const': base = 'const %d' % e.key if e.key != -1 else 'const'
        elif e.name: base = e.name
        elif e.skind in KIND and e.symno is not None: base = '%s%x' % (KIND[e.skind], e.symno)
        else: base = e.label()
        i = (sid or s.base_sid).get(e.idx)
        return '%s#%x' % (base, i) if i is not None else base

    def replay(s, **kw):
        sid, sig = s.m.replay(**kw)
        return sid, sig

    def reload_groups(s):
        out = []
        for t, grp in s.m.reloads.items():
            g = [x for x in grp if s.m.live(x)] if (s.m.has_asg and IS.LIVE_ONLY) else list(grp)
            if len(g) > 1: out.append((t, g))
        for t, grp in s.m.meets.items():
            if len(grp) > 1: out.append(('d%x' % id(grp), grp))
        return out

    def resolve(s, tok):
        tok = tok.strip(); want_id = None
        if '#' in tok: tok, _, h = tok.rpartition('#'); want_id = int(h, 16)
        hits = []
        for _, g in s.groups:
            for x in g:
                n = s.name(x).rpartition('#')[0]
                if (n == tok or x.label() == tok) and (want_id is None or x.tid == want_id) and x not in hits: hits.append(x)
        if not hits: sys.exit('no group member named %r' % tok)
        if len(hits) > 1 and want_id is None: sys.exit('%r is ambiguous: %s' % (tok, ' '.join(s.name(x) for x in hits)))
        return hits[0]

    def want(s, spec):
        chains = []
        for part in spec.split(','):
            chains.append([s.resolve(t) for t in part.split('<')])
        pairs = []
        for c in chains: pairs += list(zip(c, c[1:]))
        return pairs

    ONLY = None                                   # group indices the want applies to (--groups), else every group

    def check(s, sid, pairs):
        """(groups satisfied, groups holding a target pair) over the pairs"""
        ok = tot = 0
        for gi, (_, g) in enumerate(s.groups):
            if s.ONLY is not None and gi not in s.ONLY: continue
            ids = set(x.idx for x in g); prs = [(a, b) for a, b in pairs if a.idx in ids and b.idx in ids]
            if not prs: continue
            tot += 1
            if all(a.idx in sid and b.idx in sid and sid[a.idx] < sid[b.idx] for a, b in prs): ok += 1
        return ok, tot

    def cost(s, sid, pairs):
        """pairs of group members (other than the target pairs) whose order differs from the base replay"""
        tp = set(frozenset((a.idx, b.idx)) for a, b in pairs); n = 0; B = s.base_sid
        for _, g in s.groups:
            for x, y in itertools.combinations(g, 2):
                if x.sym == y.sym or frozenset((x.idx, y.idx)) in tp: continue
                if x.idx not in sid or y.idx not in sid or x.idx not in B or y.idx not in B: continue
                if (sid[x.idx] < sid[y.idx]) != (B[x.idx] < B[y.idx]): n += 1
        return n

    # ---- lineage
    def chain(s, e):
        out = []
        while e is not None:
            out.append(e); e = e.rpar if e.rpar is not None else e.parent
        return out[::-1]

    def run_of(s, e):
        """(start, end) of the creation run that made e"""
        k = s.pos.get(('new', e.idx))
        if k is None: return None
        for i, j in s.m.nruns.items():
            if i <= k < j: return (i, j)
        return (k, k + 1)

    def stack_before(s, k):
        """free-id stack (sid, entity that pushed it) before script position k, base replay"""
        st = []; sid = s.base_sid
        for i in range(k):
            op, e, _ = s.m.script[i]
            if op == 'del' and e.idx in sid: st.append((sid[e.idx], e))
            elif op == 'new' and st and st[-1][0] == sid.get(e.idx): st.pop()
        return st

    def lines_of(s, e, n=4):
        defs = sorted(set(l for (l, d) in e.lines if d)); uses = sorted(set(l for (l, d) in e.lines if not d))
        t = []
        if defs: t.append('def L' + ','.join(map(str, defs[:n])) + ('..' if len(defs) > n else ''))
        if uses: t.append('use L' + ','.join(map(str, uses[:n])) + ('..' if len(uses) > n else ''))
        return ' '.join(t) or 'no line'

    def srcline(s, ln):
        if not s.src or not os.path.exists(s.src): return ''
        if not hasattr(s, '_src'): s._src = open(s.src, errors='replace').read().split('\n')
        return s._src[ln - 1].strip()[:90] if 0 < ln <= len(s._src) else ''

    def first_gen(s, e):
        c = s.chain(e)
        return c[0]


def cmd_groups(t, a):
    for i, (k, g) in enumerate(t.groups):
        if not a.all and all(x.kind == 'const' for x in g): continue
        print('%3d  %s' % (i, '  '.join(t.name(x) for x in sorted(g, key=lambda x: t.base_sid.get(x.idx, 1 << 30)))))


def cmd_lineage(t, a):
    pairs = t.want(a.want); ok, tot = t.check(t.base_sid, pairs)
    print('target pairs: %s; base replay satisfies %d of %d groups' % (', '.join('%s<%s' % (t.name(x), t.name(y)) for x, y in pairs), ok, tot))
    ents = []
    for x, y in pairs:
        for e in (x, y):
            if e not in ents: ents.append(e)
    runs = {}
    for e in ents:
        print('\n%s: %d generations' % (t.name(e), len(t.chain(e))))
        for g in t.chain(e):
            r = t.run_of(g); k = t.pos.get(('new', g.idx))
            if r is None: print('    %-18s first build (pre-sweep), %s' % (t.name(g), t.lines_of(g))); continue
            grp = [x[1] for x in t.m.script[r[0]:r[1]]]; srt = sorted(grp, key=lambda x: t.base_sid.get(x.rpar.idx if x.rpar else -1, 0))
            place = sorted(grp, key=lambda x: (t.base_sid.get(x.rpar.idx, 0) if x.rpar is not None else 0)).index(g) if r[1] - r[0] > 1 else 0
            cal = t.m.script[k][2]
            print('    %-18s pass %-3s pos %-5d run %d..%d (%d pieces, created %d-th) by %s, parent %s; dies pass %s; %s' % (
                t.name(g), g.cpass, k, r[0], r[1], r[1] - r[0], place + 1, CALLERS.get(cal, '%x' % cal),
                t.name(g.rpar) if g.rpar is not None else '-', g.dpass, t.lines_of(g)))
            runs.setdefault(r, []).append(g)
    shared = [r for r, gs in runs.items() if len(set(t.first_gen(g).idx for g in gs)) > 1 or len(gs) > 1]
    for r in sorted(shared):
        gs = runs[r]
        print('\nshared re-split at %d..%d (pass %s): %s' % (r[0], r[1], gs[0].cpass, ', '.join('%s (parent %s)' % (t.name(g), t.name(g.rpar) if g.rpar is not None else '-') for g in gs)))
        st = t.stack_before(r[0])
        print('  stack top before it (id pushed-by, newest first): ' + ' '.join('%x:%s' % (i, t.name(e).rpartition('#')[0]) for i, e in st[::-1][:24]))
        k = r[0] - 1; dels = []
        while k >= 0 and t.m.script[k][0] == 'del': dels.append(t.m.script[k][1]); k -= 1
        print('  deletion run just before (%d): %s' % (len(dels), ' '.join(t.name(e) for e in dels[::-1][:30])))


def interventions(t, pairs, pre=True):
    """yield (label, kwargs-free setter, info)"""
    targets = set(); lineage = set()
    for x, y in pairs:
        for e in (x, y):
            targets.add(e.idx)
            for g in t.chain(e): lineage.add(g.idx)
    starts = sorted(set([i for i, j, asc in t.m.runs] + list(t.m.nruns)))
    for k in starts:
        for n in (1, 2, 3, 4, -1, -2, -3, -4):
            yield ('extra %+d @%d' % (n, k), dict(EXTRA_AT={k: n}), k)
    kids = collections.defaultdict(list)
    for e in t.m.ents:
        if e.rpar is not None: kids[e.rpar.idx].append(e)
    def closure(e):
        out = {e.idx}; q = [e]
        while q:
            x = q.pop()
            for c in kids[x.idx]:
                if c.idx not in out: out.add(c.idx); q.append(c)
        return out
    for op, e, _ in t.m.script:
        if op != 'new' or e.rpar is not None: continue      # roots of lineages only (a piece's absence = alias)
        c = closure(e)
        if c & targets: continue
        yield ('skip %s' % t.name(e), dict(SKIP=c), e)
    for i, j in t.m.nruns.items():
        grp = [x[1] for x in t.m.script[i:j]]
        byp = collections.Counter(x.rpar.idx for x in grp if x.rpar is not None)
        for x in grp:
            if x.rpar is not None and byp[x.rpar.idx] == 1: yield ('alias %s (parent %s)' % (t.name(x), t.name(x.rpar)), dict(ALIAS={x.idx}), x)
        for x in grp:
            if x.idx not in lineage or x.rpar is None: continue
            keys = sorted(set(t.base_sid.get(y.rpar.idx) for y in grp if y.rpar is not None and y is not x) - {None})
            for kk in keys:
                for d in (-0.5, 0.5):
                    yield ('key %s %s parent #%x' % (t.name(x), 'after' if d > 0 else 'before', kk), dict(KEYOVR={x.idx: kk + d}), x)
    inrun = set()
    for i, j in t.m.nruns.items(): inrun |= set(range(i, j))
    for i, j, asc in t.m.runs:
        if asc: inrun |= set(range(i, j))
    for k in range(len(t.m.script) - 1):
        (o1, e1, c1), (o2, e2, c2) = t.m.script[k], t.m.script[k + 1]
        if o1 == o2 and k not in inrun and k + 1 not in inrun and e1.rpar is None and e2.rpar is None:
            yield ('swap %s %s @%d' % (o1, ' '.join((t.name(e1), t.name(e2))), k), dict(SWAP=k), (k, e1, e2))
    # the first build makes its webs in ascending symbol number (BACKEND id2): a local declared elsewhere, a parameter
    # or a temporary numbered elsewhere is one web made at another place of that run
    fb = first_build(t)
    if fb is not None:
        lo, hi = fb
        ents = [t.m.script[k][1] for k in range(lo, hi)]
        lastpar = max([i for i, e in enumerate(ents) if e.skind == 5] + [0])
        for i, e in enumerate(ents):
            if e.kind == 'const' or (t.name(e).startswith('__imp_')): continue
            for j in range(hi - lo):
                if j == i or j == i + 1: continue
                # realisable as a dead first assignment (`x = 0;`, declaration hoisted) of a named local: only earlier, after the parameters
                ok = bool(e.name) and e.skind == 4 and lastpar < j < i
                yield ('decl%s %s before %s' % ('*' if ok else '', t.name(e), t.name(ents[j])), dict(FB=(lo, hi), PIJ=((i, j),)), (e, ents[j], ok))
    if pre:
        for e in t.m.swept: yield ('pre drop %s' % t.name(e), dict(drop=(e.idx,)), e)
        for v in range(64): yield ('pre add const (value mod 64 = %d) first' % v, dict(extra=(64 * 1000 + v,)), None)
        kept = [e for e in t.m.pre]
        for i, e in enumerate(kept):
            if e.swept: continue
            for j in range(len(kept)):
                if j == i: continue
                yield ('pre move %s to place %d (before %s)' % (t.name(e), j, t.name(kept[j]) if j < len(kept) else 'end'), dict(PREMOVE=(i, j)), e)


class Ghost:
    n = 0
    def __init__(g):
        Ghost.n += 1; g.idx = -Ghost.n; g.tid = -1; g.rpar = None; g.parent = None; g.sym = None; g.name = 'ghost'; g.kind = 'web'; g.key = None


def ghost_ivs(t, pairs, nmax=2):
    starts = sorted(set([i for i, j, asc in t.m.runs] + list(t.m.nruns)))
    dstarts = [i for i, j, asc in t.m.runs if t.m.script[i][0] == 'del']
    for c in starts:
        for r in [x for x in dstarts if x > c] + [None]:
            for n in range(1, nmax + 1):
                gs = [Ghost() for _ in range(n)]
                kw = dict(GHOST_NEW={c: gs})
                if r is not None: kw['GHOST_DEL'] = {r: gs}
                yield ('ghost %d made @%d %s' % (n, c, 'dies @%d' % r if r is not None else 'lives on'), kw, (n, c, r))


def where(t, k):
    op, e, cal = t.m.script[k]
    if op == 'new':
        run = [x[1] for x in t.m.script[k:t.m.nruns.get(k, k + 1)]]
        return 'pass %s, before the creation of %s (%s)' % (e.cpass, ' '.join(t.name(x) for x in run[:3]), t.lines_of(run[0], 3))
    j = next((j for i, j, asc in t.m.runs if i == k), k + 1)
    dels = [x[1] for x in t.m.script[k:j]]
    return 'pass %s, the deletion run of %d by %s (%s%s)' % (e.dpass, len(dels), CALLERS.get(cal, '%x' % cal), ' '.join(t.name(x) for x in dels[:4]), '..' if len(dels) > 4 else '')


def first_build(t):
    """script range of the first build's web creations (one caller, pass 0, from position 0)"""
    S = t.m.script
    if not S or S[0][0] != 'new': return None
    c = S[0][2]; hi = 0
    while hi < len(S) and S[hi][0] == 'new' and S[hi][2] == c: hi += 1
    return (0, hi) if hi > 1 else None


def apply(t, kw, stop=None):
    """replay with the intervention kw; stop: entity indices after whose creation the replay may stop (idsim STOP_WHEN:
    the ids of the rest are then missing, so check() only)"""
    IS.STOP_WHEN = stop
    try: return _apply(t, kw)
    finally: IS.STOP_WHEN = None


def _apply(t, kw):
    for n in ('EXTRA_AT', 'KEYOVR'): getattr(IS, n).clear()
    IS.SKIP.clear(); IS.ALIAS.clear(); IS.PREORDER = None
    rk = {}; sw = kw.get('SWAP'); pm = kw.get('PERM'); saved = None
    if pm is None and 'FB' in kw:                  # decl moves: the permutation is built here (one list per replay, not per intervention)
        lo, hi = kw['FB']; L = list(range(hi - lo))
        for i, j in kw['PIJ']:
            L.remove(i); L.insert(L.index(j), i)
        pm = (lo, hi, L)
    if 'PREMOVE' in kw:
        i, j = kw['PREMOVE']; o = [x.idx for x in t.m.pre]; e = o.pop(i); o.insert(j, e); kw = dict(kw, PREORDER=o)
    if sw is not None: t.m.script[sw], t.m.script[sw + 1] = t.m.script[sw + 1], t.m.script[sw]
    if pm is not None:
        lo, hi, order = pm; saved = t.m.script[lo:hi]; t.m.script[lo:hi] = [saved[i] for i in order]
    for k, v in kw.items():
        if k in ('SWAP', 'PERM', 'PIJ', 'FB', 'PREMOVE'): continue
        if k == 'EXTRA_AT': IS.EXTRA_AT.update(v)
        elif k == 'KEYOVR': IS.KEYOVR.update(v)
        elif k == 'SKIP': IS.SKIP.update(v)
        elif k == 'ALIAS': IS.ALIAS.update(v)
        elif k == 'PREORDER': IS.PREORDER = v
        elif k == 'GHOST_NEW': IS.GHOST_NEW.update(v)
        elif k == 'GHOST_DEL': IS.GHOST_DEL.update(v)
        else: rk[k] = v
    try: sid, _ = t.m.replay(**rk)
    finally:
        IS.GHOST_NEW.clear(); IS.GHOST_DEL.clear()
        if sw is not None: t.m.script[sw], t.m.script[sw + 1] = t.m.script[sw + 1], t.m.script[sw]
        if saved is not None: t.m.script[pm[0]:pm[1]] = saved
        for n in ('EXTRA_AT', 'KEYOVR'): getattr(IS, n).clear()
        IS.SKIP.clear(); IS.ALIAS.clear(); IS.PREORDER = None
    return sid


KINDS = {'pre': 'first-appearance order of constants/addresses (source order of literals)', 'skip': 'a web/temporary absent',
         'decl': 'first-build web order = symbol-number order (a local is numbered at its first assignment): decl* = realisable by a dead first assignment',
         'ghost': 'one or two more webs (a stand-in temporary / local) alive from one point to a deletion run',
         'alias': 'a value not re-split there', 'swap': 'two neighbouring deletions / creations in the other order (serving / tuple order)', 'extra': 'more / fewer deletions before a run (stack depth)',
         'key': 'parent order inside a re-split (needs an earlier-generation fact: run lineage on the parents)'}


def explain(t, lab, info):
    """the source reading of one intervention"""
    if lab.startswith('extra'):
        k = info; n = int(lab.split()[1])
        op, e, cal = t.m.script[k]
        run = [x[1] for x in t.m.script[k:t.m.nruns.get(k, k + 1)]] if op == 'new' else []
        what = ('creation run of %d by %s (pass %s): %s' % (len(run), CALLERS.get(cal, '%x' % cal), e.cpass, ' '.join(t.name(x) for x in run[:6]))
                if op == 'new' else 'deletion of %s (pass %s, by %x)' % (t.name(e), e.dpass, cal))
        j = k - 1; dels = []
        while j >= 0 and t.m.script[j][0] == 'del': dels.append(t.m.script[j][1]); j -= 1
        s = 'before the %s' % what
        if dels: s += '\n        preceded by %d deletions, newest last: %s' % (len(dels), ' '.join('%s[%s]' % (t.name(x), t.lines_of(x, 2)) for x in dels[::-1][-6:]))
        s += '\n        reading: %s' % ('%d more web(s) that die in that deletion run (an extra temporary / value with a piece there)' % n if n > 0 else
                                       '%d fewer: one of the last deletions absent, or %d more live record(s) created before it' % (-n, -n))
        return s
    if lab.startswith('skip'):
        e = info; ls = sorted(set(l for (l, d) in e.lines))
        return '%s absent (created pass %s, deleted pass %s); %s%s' % (t.name(e), e.cpass, e.dpass, t.lines_of(e),
                                                                     ('\n        L%d: %s' % (ls[0], t.srcline(ls[0]))) if ls and t.srcline(ls[0]) else '')
    if lab.startswith('alias'):
        e = info
        return 'parent %s not split in pass %s (one piece fewer, its id kept); parent %s' % (t.name(e.rpar), e.cpass, t.lines_of(e.rpar))
    if lab.startswith('decl'):
        e, f, ok = info
        return '%s (symbol %s, %s) numbered just below %s (symbol %s, %s)%s' % (t.name(e), '%x' % e.symno if e.symno is not None else '?', t.lines_of(e, 3),
                                                                         t.name(f), '%x' % f.symno if f.symno is not None else '?', t.lines_of(f, 3),
            '\n        realise: a dead `%s = 0;` (declaration hoisted, WORKAROUND(decl)) just before the first assignment of %s' % (t.name(e).rpartition('#')[0].lstrip('_'), t.name(f).rpartition('#')[0].lstrip('_')) if ok else
            ('\n        realise: name the temporary - a const local holding the same expression, defined at entry and used'
             ' at every site (goody_box r75: the Vehs[veh_id] offset as `veh_off`, 12 -> 2 rows); a plain copy of a'
             ' parameter or a pointer local is propagated away' if t.name(e).startswith('tmp') else
             '\n        (not a hoist of a named local: a parameter or a later numbering)'))
    if lab.startswith('ghost'):
        n, c, r = info
        return 'made: %s\n        dies: %s' % (where(t, c), where(t, r) if r is not None else 'not before the target re-split (lives on)')
    if lab.startswith('swap'):
        k, e1, e2 = info
        return '%s [%s] and %s [%s] the other way round (pass %s)' % (t.name(e1), t.lines_of(e1, 3), t.name(e2), t.lines_of(e2, 3), e1.cpass if t.m.script[k][0] == 'new' else e1.dpass)
    if lab.startswith('pre add'):
        return 'a single-use constant (or address with that symbol number mod 64) first in the body: the sweep frees its id last'
    if lab.startswith('pre drop'):
        e = info
        return 'single-use %s not in the source (or used twice)' % t.name(e)
    if lab.startswith('pre move'):
        return 'that constant/address first appears elsewhere in the IL order (an earlier/later first use in the source)'
    if lab.startswith('key'):
        e = info
        return 'parent %s (first generation %s, %s) must have an id on the other side: a parent-order fact of an earlier generation' % (
            t.name(e.rpar), t.name(t.first_gen(e)), t.lines_of(t.first_gen(e)))
    return ''


def family(lab, info):
    """decl / pre-move interventions of one moved entity form a family over target positions (None: a single one)"""
    if lab.startswith('decl'): return ('decl', info[0].idx)
    if lab.startswith('pre move'): return ('pre move', info.idx)
    return None


def scan_family(t, pairs, items, grid, evalf):
    """Evaluate a family of moves of one entity at a grid of positions and bisect wherever two neighbouring evaluated
    positions differ (target ids, satisfied groups or realisability), instead of replaying every position (enemy_move:
    3.2 million first-build moves). Positions between two evaluated ones with the same outcome are taken to share it:
    a move changes the entity's id relative to the entities it passes, so the outcome is a step function of the
    position except where an unevaluated blip sits between equal neighbours (--exhaustive replays them all)."""
    n = len(items); memo = {}
    def at(k):
        if k not in memo: memo[k] = evalf(items[k])
        return memo[k]
    pts = sorted(set(list(range(0, n, max(1, n // grid))) + [n - 1]))
    stack = list(zip(pts, pts[1:]))
    while stack:
        lo, hi = stack.pop()
        if hi - lo < 2 or at(lo)[0] == at(hi)[0]: continue
        mid = (lo + hi) // 2; stack += [(lo, mid), (mid, hi)]
    ks = sorted(memo)
    out = []                                   # (outcome, first index, last index) per run of equal outcome
    for k in ks:
        if out and out[-1][0][0] == memo[k][0]: out[-1][2] = k
        else: out.append([memo[k], k, k])
    return out, len(memo)


def cmd_solve(t, a):
    import time
    pairs = t.want(a.want); ok0, tot = t.check(t.base_sid, pairs)
    print('target: %s; base satisfies %d of %d groups' % (', '.join('%s<%s' % (t.name(x), t.name(y)) for x, y in pairs), ok0, tot))
    res = []; partial = []; cand = []; tg = set(x.idx for pr in pairs for x in pr)
    t0 = time.time(); nrep = [0]; ntried = [0]; stopped = [False]
    def evalf(it):
        lab, kw, info = it
        # the target pieces' ids are final once they exist: replay up to there, and the whole script only for the
        # interventions that are kept (cost and identity need every group)
        sid = apply(t, kw, stop=tg if a.early else None); nrep[0] += 1; ok, _ = t.check(sid, pairs)
        if a.early and (ok == tot or ok > ok0): sid = apply(t, kw)
        c = t.cost(sid, pairs) if ok == tot or ok > ok0 else None
        h = hash(tuple(sorted((k, v) for k, v in sid.items() if k >= 0))) if ok == tot else None
        moved = any(sid.get(i) != t.base_sid.get(i) for i in tg)
        return ((ok, c, tuple(sid.get(i) for i in sorted(tg)), lab.startswith('decl*')), h, moved)
    def take(it, out):
        lab, kw, info = it; (ok, c, _, _), h, moved = out
        if ok == tot: res.append((c, lab, kw, info, h))
        elif ok > ok0: partial.append((ok, -c, lab, kw, info))
        if a.pairs and moved and lab.split()[0] not in ('key', 'pre', 'ghost', 'decl', 'decl*'): cand.append(it)
    def flush(buf):
        if not buf: return
        ntried[0] += len(buf)
        if a.exhaustive or len(buf) <= a.grid:
            for it in buf: take(it, evalf(it))
            return
        runs, _ = scan_family(t, pairs, buf, a.grid, evalf)
        for out, i, j in runs:
            it = buf[i]
            if j > i: it = (it[0] + ' (same outcome through %s)' % buf[j][0].split(' before ', 1)[-1].split(' to place ', 1)[-1], it[1], it[2])
            take(it, out)
    ivs = interventions(t, pairs, pre=not a.no_pre)
    if a.ghosts: ivs = itertools.chain(ivs, ghost_ivs(t, pairs))
    buf = []; fam = None
    for it in ivs:
        if a.budget and time.time() - t0 > a.budget: stopped[0] = True; break
        f = family(it[0], it[2])
        if f is None or f != fam: flush(buf); buf = []; fam = f
        if f is None:
            ntried[0] += 1; take(it, evalf(it))
        else: buf.append(it)
    if not stopped[0]: flush(buf)
    res.sort(key=lambda r: (r[0], r[1]))
    print('%d interventions covered by %d replays in %.0f s%s; %d give the wanted order in every group; %d in more groups than the base' % (
        ntried[0], nrep[0], time.time() - t0, ' (STOPPED at --budget, the rest not tried)' if stopped[0] else '', len(res), len(partial)))
    for kind in ('pre', 'decl', 'skip', 'alias', 'swap', 'ghost', 'extra', 'key'):
        rs = [r for r in res if r[1].startswith(kind)]
        if kind == 'decl': rs.sort(key=lambda r: (not r[1].startswith('decl*'), r[0]))
        if not rs: continue
        print('\n%s: %d (best cost %d)' % (KINDS[kind], len(rs), rs[0][0]))
        seen = {}
        for c, lab, kw, info, h in rs:
            if h in seen: seen[h][1].append(lab); continue
            seen[h] = (c, [lab], info)
        for h, (c, labs, info) in list(seen.items())[:a.top]:
            print('  cost %-3d %s%s' % (c, labs[0], ' (same ids: %s)' % '; '.join(labs[1:4]) + ('...' if len(labs) > 4 else '') if len(labs) > 1 else ''))
            x = explain(t, labs[0], info)
            if x: print('        ' + x)
    if not res and partial:
        print('partial (groups satisfied / %d):' % tot)
        for ok, c, lab, kw, info in sorted(partial, key=lambda r: (-r[0], -r[1]))[:a.top]: print('  %d  cost %-3d %s' % (ok, -c, lab))
    if a.pairs:
        print('\ntwo interventions (each moves a target piece\'s id on its own; no key/pre/ghost/decl):')
        print('  %d candidates' % len(cand))
        found = []
        for (l1, k1, i1), (l2, k2, i2) in itertools.combinations(cand, 2):
            if 'PIJ' in k1 and 'PIJ' in k2:          # two first-build moves: compose them
                kw = dict(FB=k1['FB'], PIJ=k1['PIJ'] + k2['PIJ'])
            elif set(k1) & set(k2): continue
            else: kw = dict(k1); kw.update(k2)
            sid = apply(t, kw); ok, _ = t.check(sid, pairs)
            if ok == tot: found.append((t.cost(sid, pairs), l1, l2, i1, i2))
        found.sort(key=lambda r: r[0])
        print('  %d pairs give the wanted order' % len(found))
        for c, l1, l2, i1, i2 in found[:a.top]:
            print('  cost %-3d %s  +  %s\n        %s\n        %s' % (c, l1, l2, explain(t, l1, i1), explain(t, l2, i2)))


def ekey(t, e, lmap=None):
    """an entity's identity across two traces of variants: name (temporaries by their lines, symbol numbers move),
    creation pass, lines (B's lines mapped to A's through the two sources, lmap)"""
    n = t.name(e).rpartition('#')[0]
    if re.match(r'(tmp|local|sym@?)[0-9a-f]+$', n): n = n.rstrip('0123456789abcdef').rstrip('@') or n
    ls = set(l for l, d in e.lines)
    if lmap is not None: ls = set(lmap[l] for l in ls if l in lmap)
    return (n, e.cpass, tuple(sorted(ls)))


def line_map(fa, fb):
    """line of B -> line of A for the unchanged lines"""
    import difflib
    A = open(fa, errors='replace').read().split('\n'); B = open(fb, errors='replace').read().split('\n')
    m = {}
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, A, B, autojunk=False).get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1): m[j1 + k + 1] = i1 + k + 1
    return m


def cmd_diff(a):
    A = Trace(a.log); B = Trace(a.other)
    lm = line_map(a.srca, a.srcb) if a.srca and a.srcb else None
    ia = {v: v for v in lm.values()} if lm else None
    ka = collections.Counter(ekey(A, e, ia) for e in A.m.ents); kb = collections.Counter(ekey(B, e, lm) for e in B.m.ents)
    only_a = ka - kb; only_b = kb - ka
    print('records: %d / %d; only in A %d, only in B %d' % (len(A.m.ents), len(B.m.ents), sum(only_a.values()), sum(only_b.values())))
    for tag, T, only in (('A', A, only_a), ('B', B, only_b)):
        for e in T.m.ents:
            k = ekey(T, e, lm if tag == 'B' else ia)
            if only.get(k):
                only[k] -= 1
                print('  only %s: %-16s pass %-3s pos %-5s dies pass %-4s %s' % (tag, T.name(e), e.cpass, T.pos.get(('new', e.idx)), e.dpass, T.lines_of(e, 6)))
    # order differences: the sweep (constants/addresses: bucket = value or symbol number mod 64) and the event stream
    sa = [A.name(x[2]) for x in A.m.sweep_order()]; sb = [B.name(x[2]) for x in B.m.sweep_order()]
    if [ekey(A, x[2], ia) for x in A.m.sweep_order()] != [ekey(B, x[2], lm) for x in B.m.sweep_order()]:
        print('sweep order differs:\n  A %s\n  B %s' % (' '.join(sa[:40]), ' '.join(sb[:40])))
        kb2 = {}
        for e in B.m.pre: kb2.setdefault(ekey(B, e, lm), e)
        for e in A.m.pre:
            f = kb2.get(ekey(A, e, ia))
            if f is not None and e.swept and (e.key & 63) != (f.key & 63): print('  bucket %s %d -> %s %d' % (A.name(e), e.key & 63, B.name(f), f.key & 63))
    ea = [(op, ekey(A, e, ia)) for op, e, _ in A.m.script]; eb = [(op, ekey(B, e, lm)) for op, e, _ in B.m.script]
    i = next((k for k in range(min(len(ea), len(eb))) if ea[k] != eb[k]), None)
    if i is not None:
        print('event streams first differ at %d (pass A %s / B %s):' % (i, A.m.script[i][1].cpass, B.m.script[i][1].cpass))
        for k in range(max(0, i - 2), min(i + 6, len(ea), len(eb))):
            print('  %5d  A %s %-18s  B %s %-18s' % (k, ea[k][0], A.name(A.m.script[k][1]), eb[k][0], B.name(B.m.script[k][1])))
    if a.want:
        for tag, T in (('A', A), ('B', B)):
            try:
                pairs = T.want(a.want); tg = set(x.idx for pr in pairs for x in pr)
                print('%s want %s: %s' % (tag, '%d/%d' % T.check(T.base_sid, pairs), ' | '.join('  '.join(T.name(x) for x in sorted(g, key=lambda x: T.base_sid.get(x.idx, 0))) for _, g in T.groups if tg & set(x.idx for x in g))))
            except SystemExit as e: print('%s want: %s' % (tag, e))


def screen_one(a, key, reps, lane):
    import subprocess
    root = os.path.abspath(os.path.join(H, '../../../..'))
    src = open(os.path.join(root, a.unit)).read()
    for old, new in reps:
        if old not in src: return key, None, 'replacement text not found', ''
        src = src.replace(old, new, 1)
    path = os.path.join(a.out, key + '.cpp'); open(path, 'w').write(src)
    env = dict(os.environ, VC6TRACE_LANE=str(lane), FE_SLIM='0')
    tag = 'ido_%s_%s' % (os.path.basename(a.out.rstrip('/')), key)
    S = os.path.join(a.scratch, 'l%d' % lane)
    p = subprocess.run(['uv', 'run', 'python', os.path.abspath(__file__), 'trace', S, a.unit, a.addr, '--src', path, '--tag', tag], cwd=root, env=env, capture_output=True, text=True)
    log = p.stdout.strip().split('\n')[-1] if p.stdout.strip() else ''
    f = subprocess.run(['uv', 'run', 'python', 'recovery/tools/fe.py', a.unit, a.addr, '--src', path, '--quiet', '--pfx', str(lane)], cwd=root, env=env, capture_output=True, text=True)
    m = re.search(r'diff=(\d+)', f.stdout); rows = int(m.group(1)) if m else None
    st = ''; grp = ''
    if log and os.path.exists(log):
        try:
            t = Trace(log)
            if BASE is not None:          # the base's target pieces, found in the variant by name class, pass and (mapped) lines
                lm = line_map(os.path.join(root, a.unit), path); ia = {v: v for v in lm.values()}
                bt, bpairs = BASE
                ingrp = set(x.idx for _, g in t.groups for x in g)
                cand = collections.defaultdict(list)
                for e in t.m.ents: cand[ekey(t, e, lm)].append(e)
                def find(x):
                    c = cand.get(ekey(bt, x, ia), [])
                    c = [e for e in c if e.idx in ingrp] or c
                    if not c: raise SystemExit('no counterpart of %s' % bt.name(x))
                    return c[-1]
                pairs = [(find(x), find(y)) for x, y in bpairs]
            else: pairs = t.want(a.want)
            ok, tot = t.check(t.base_sid, pairs); st = '%d/%d' % (ok, tot)
            tg = set(x.idx for pr in pairs for x in pr)
            grp = ' | '.join('  '.join(t.name(x) for x in sorted(g, key=lambda x: t.base_sid.get(x.idx, 0))) for _, g in t.groups if tg & set(x.idx for x in g))[:300]
        except SystemExit as e:
            st = 'want?'
            grp = ' | '.join('  '.join(t.name(x) for x in sorted(g, key=lambda x: t.base_sid.get(x.idx, 0))) for _, g in t.groups
                             if len(g) <= 6 and sum(1 for x in g if x.kind != 'const') >= 2)[:300]
        except Exception as e: st = 'err %s' % e
    else: st = 'no trace'
    return key, rows, st, grp


BASE = None


def cmd_screen(a):
    from concurrent.futures import ThreadPoolExecutor
    global BASE
    if a.base:
        bt = Trace(a.base); BASE = (bt, bt.want(a.want))
    ns = {}; exec(open(a.deck).read(), ns); V = ns['V']
    lo, _, hi = a.lanes.partition('-'); lanes = list(range(int(lo), int(hi or lo) + 1))
    os.makedirs(a.out, exist_ok=True)
    keys = list(V); out = []
    import queue
    q = queue.Queue()
    for l in lanes: q.put(l)
    def job(k):
        l = q.get()
        try: return screen_one(a, k, V[k], l)
        finally: q.put(l)
    with ThreadPoolExecutor(len(lanes)) as ex:
        for key, rows, st, grp in ex.map(job, keys):
            line = '%-24s rows %-5s want %-8s %s' % (key, rows, st, grp)
            print(line, flush=True); out.append(line)
    open(os.path.join(a.out, 'screen.txt'), 'w').write('\n'.join(out) + '\n')


def main():
    ap = argparse.ArgumentParser(); sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('trace'); p.add_argument('scratch'); p.add_argument('unit'); p.add_argument('func'); p.add_argument('--src'); p.add_argument('--tag')
    for n in ('groups', 'lineage', 'solve'):
        p = sub.add_parser(n); p.add_argument('log'); p.add_argument('--src', help='source file for line excerpts')
        if n == 'groups': p.add_argument('--all', action='store_true', help='also groups of constants only')
        else:
            p.add_argument('--want', required=True)
            p.add_argument('--groups', help='only these group indices (from `groups`) must hold the wanted order, e.g. the ones whose loads reach code')
        if n == 'solve':
            p.add_argument('--top', type=int, default=15); p.add_argument('--pairs', action='store_true'); p.add_argument('--no-pre', action='store_true')
            p.add_argument('--ghosts', action='store_true', help='also one or two extra webs made at every run start and deleted in every later deletion run')
            p.add_argument('--grid', type=int, default=24, help='decl / pre-move families: evaluated positions per moved entity before bisecting')
            p.add_argument('--exhaustive', action='store_true', help='replay every decl / pre-move position (millions on a large function)')
            p.add_argument('--budget', type=float, default=0, help='stop after this many seconds and report what was tried')
            p.add_argument('--no-early', dest='early', action='store_false', help='replay the whole script for every intervention (default: stop once the target pieces exist)')
    p = sub.add_parser('diff'); p.add_argument('log'); p.add_argument('other'); p.add_argument('--want')
    p.add_argument('--srca', help="A's source (lines of B are mapped to A's)"); p.add_argument('--srcb')
    p = sub.add_parser('screen'); p.add_argument('unit'); p.add_argument('addr'); p.add_argument('--deck', required=True); p.add_argument('--want', required=True)
    p.add_argument('--scratch', default='/home/fran6co/code/OpenSMACX/.opensmacx/work/vc6trace'); p.add_argument('--lanes', default='6-14'); p.add_argument('--out', required=True)
    p.add_argument('--base', help="trace log of the unchanged unit: --want is resolved there and its pieces are found in each variant by pass and lines")
    a = ap.parse_args()
    if a.cmd == 'trace': return take(a)
    if a.cmd == 'screen': return cmd_screen(a)
    if a.cmd == 'diff': return cmd_diff(a)
    t = Trace(a.log, a.src)
    if getattr(a, 'groups', None): t.ONLY = set(int(x) for x in a.groups.split(','))
    {'groups': cmd_groups, 'lineage': cmd_lineage, 'solve': cmd_solve}[a.cmd](t, a)


if __name__ == '__main__':
    main()
