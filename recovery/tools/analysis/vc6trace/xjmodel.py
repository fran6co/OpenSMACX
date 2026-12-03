#!/usr/bin/env python3
"""xjmodel.py: VC6's cross-jumping (BACKEND 9.3a/9.3b) and block placement (9.4), modelled from the tuples the compiler
sees, calibrated against the traced decisions, and inverted against the image (round 28, w6b, 2026-12-03).

  uv run python xjmodel.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--show]      calibrate one function
  uv run python xjmodel.py <scratch> --corpus <unit>[,<unit>..] [--max N] [--json OUT]  calibrate every exact function

The trace (vc6trace.py with the hooks below) records, at every 9.3b call (0x1073d0c1), the label's reference list in
list order with 0x30 tuples before each jump; at every 9.3a call (0x1073d4a0) the 0x30 tuples before the jmp and
before its label; at every 9.4 candidate (0x10738d83) the target block. Each tuple carries the fields that the
compiler's own comparison (0x1073d20d / 0x1073d320 / 0x1073d38a) reads, so equality is the compiler's equality,
not the listing text. The model replays each call from those inputs and is checked against the compiler's
outcome (pairs tried, run length, size sum, merge / swap / refusal; 9.4 move / copy / kept and size).
See README.md "xjmodel" for the rules."""
import sys, os, re, json, argparse, collections, types
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import vc6trace as VT

HOOKS = [('x3b', 0x3d0c1, '-', 'ecx [[ecx+18]+28] ecx:R30'),                                    # 9.3b: label, its list
         ('x3a', 0x3d4a3, '-', 'ecx ecx:P30 [[[ecx+18]+14]+32]:P30'),                           # 9.3a: jmp side, label side
         ('x94', 0x38d87, '-', 'esi [[[esi+18]+14]+32]:F40 [[[esi+18]+14]+32]:P3'),             # 9.4: target block, before it
         ('xsz', 0x400d5, '-', 'ebp eax'),                                                      # 9.3b size sum: tuple, bytes
         ('x9z', 0x38f6f, '-', 'esi eax'),                                                      # 9.4 size sum: tuple, bytes
         ('xrt', 0x3dca, '-', 'ecx [[[ecx+18]+14]+28] [[edx+18]+28] [esp]-M [M+ac348]'),       # retarget: jump, old label, new label, caller, run
         ('xpr', 0x25c8, 'a', '[[ecx+18]+28] edx [esp]-M')]                                     # a reference prepended to a label's list (also while reading): label, jump, caller
THR = 20

# ---------------------------------------------------------------- tuples and the compiler's equality
def _ops(s, i):
    """parse '(node;node;..)' at s[i] -> (list of nodes, next index); node = dict(f=[9 ints], sub=[node or None]*2)"""
    assert s[i] == '('; i += 1; nodes = []
    while s[i] != ')':
        j = i
        while s[j] not in '(;)': j += 1
        f = [int(x, 16) for x in s[i:j].split(':')]; node = dict(f=f, sub=[])
        i = j
        while s[i] == '(':
            sub, i = _ops(s, i); node['sub'].append(sub[0] if sub else None)
        nodes.append(node)
        if s[i] == ';': i += 1
    return nodes, i + 1

class T:
    __slots__ = ('t', 'op', 'w8', 'kind', 'real', 'lab', 'tgt', 'cond', 'w10', 'w0a', 'w20', 'r14', 'r18', 'o18', 'o1c', 'mark', 'size', 'cnt', 'lt', 'ltn')
    def __init__(s, w):
        head, _, rest = w.partition('|'); p = head.split('.')
        s.t = int(p[0], 16); s.op = int(p[1], 16); s.w8 = int(p[2], 16); s.kind = s.w8 & 0xff; s.real = (s.w8 >> 8) & 1
        s.lab = s.tgt = s.cond = s.w10 = s.w0a = s.w20 = s.r14 = s.r18 = None; s.o18 = s.o1c = None; s.mark = None; s.size = None; s.cnt = 0
        if s.kind == 0x1a and len(p) > 3: s.lab = int(p[3], 16)
        s.lt = s.ltn = None
        if s.kind == 0x11 and len(p) > 5: s.tgt = int(p[3], 16); s.cond = int(p[4], 16); s.w10 = int(p[5], 16)
        if s.kind == 0x11 and len(p) > 7: s.lt = int(p[6], 16); s.ltn = int(p[7], 16)
        if rest:
            q = rest.split('|', 4); s.w0a, s.w20, s.r14, s.r18 = (int(x, 16) for x in q[:4])
            o, i = _ops(q[4], 0); s.o18 = o; o, i = _ops(q[4], i); s.o1c = o
    @property
    def counter(s): return (s.w10 >> 16) & 0xffff if s.w10 is not None else 0
    def ujmp(s): return s.kind == 0x11 and not s.cond and s.op != 0x18b
    def labelish(s): return s.kind == 0x1a or s.op == 0x1bc
    def __repr__(s): return 'T(%x op%x k%x)' % (s.t, s.op, s.kind)

def walk(v):
    """'{a b c}' walk text -> [T]; a :R walk -> [(mark, [T jump, T before, ..])]"""
    # an unreadable walk arrives as a bare value (time_warp 0x5AEDE0's x94 records): no tuples
    if v is None or not isinstance(v, str): return []
    if v.startswith('['):
        out = []
        for m in re.finditer(r'\[(\S+) ([^\]]*)\]', v): out.append((int(m.group(1), 16), [T(w) for w in m.group(2).split()]))
        return out
    return [T(w) for w in v.split()]

def size_eq(a, b):   # 0x10703053
    if a == b: return True
    ca, cb = (a & 0xffff) >> 12, (b & 0xffff) >> 12
    if (1 << ca) & 0xe and (1 << cb) & 0xe: return (a ^ b) & 0xfff == 0
    return False

def node_eq(a, b):   # 0x1073d38a
    if a is None or b is None: return a is None and b is None
    fa, fb = a['f'], b['f']; k = fa[0]
    if k != fb[0] or not size_eq(fa[1], fb[1]): return False
    if k == 1: return fa[5] == fb[5]                     # +0x18
    if k in (2, 3, 4): return fa[4] == fb[4]             # +0x14
    if k in (5, 6):
        if fa[7] != fb[7] or fa[8] != fb[8] or (fa[3] ^ fb[3]) & 7 or (fa[2] ^ fb[2]) & 0xf: return False
        sa = a['sub'] + [None, None]; sb = b['sub'] + [None, None]
        return node_eq(sa[0], sb[0]) and node_eq(sa[1], sb[1])
    if k == 7: return fa[5] == fb[5] and fa[6] == fb[6]
    if k in (10, 11): return True
    return False

def list_eq(a, b):   # 0x1073d320: kind-0xb nodes skipped
    a = [n for n in (a or []) if n['f'][0] != 0xb]; b = [n for n in (b or []) if n['f'][0] != 0xb]
    return len(a) == len(b) and all(node_eq(x, y) for x, y in zip(a, b))

def tuple_eq(a, b):  # 0x1073d20d
    if a.op != b.op: return False
    k = a.kind
    if k in (0xc, 0xd, 0xf, 0xe):
        if (a.w0a ^ b.w0a) & 0xfff or not list_eq(a.o1c, b.o1c) or not list_eq(a.o18, b.o18): return False
        return k != 0xe or a.w20 == b.w20
    if k == 0x11:   # 0x1073d272: same condition byte (+0xa) and the same label, or two labels stacked (one follows the other)
        if (a.w8 >> 16) & 0xff != (b.w8 >> 16) & 0xff: return False
        if a.tgt == b.tgt: return True
        return a.lt is not None and b.lt is not None and (a.ltn == b.lt or b.ltn == a.lt)
    if k == 0x17: return a.r18 == b.r18
    if k == 0x18: return a.r14 == b.r14
    return False

def sig(a):
    """hashable key with the same equality as tuple_eq (for sizes and grouping)"""
    def n(x):
        if x is None: return None
        f = x['f']; return (f[0], f[1] & 0xfff, f[2] & 0xf, f[3] & 7, f[4], f[5], f[6], f[7], f[8], tuple(n(y) for y in x['sub']))
    return (a.op, a.kind, (a.w0a or 0) & 0xfff, a.w20 if a.kind == 0xe else None, a.tgt, (a.w8 >> 16) & 0xff if a.kind == 0x11 else None,
            tuple(n(x) for x in (a.o18 or []) if x['f'][0] != 0xb), tuple(n(x) for x in (a.o1c or []) if x['f'][0] != 0xb),
            a.r18 if a.kind == 0x17 else None, a.r14 if a.kind == 0x18 else None)

# ---------------------------------------------------------------- a local tuple graph built from the back-walks
class G:
    def __init__(s):
        s.by = {}; s.prev = {}; s.nxt = {}; s.fake = 0x10000000
    def add_walk(s, ts):
        """ts = [t0, t0's prev, its prev, ..] (a :P or :R walk)"""
        objs = []
        for t in ts:
            o = s.by.setdefault(t.t, t); objs.append(o)
        for a, b in zip(objs, objs[1:]):
            s.prev.setdefault(a.t, b.t); s.nxt.setdefault(b.t, a.t)
        return objs
    def P(s, t): x = s.prev.get(t.t); return s.by.get(x) if x is not None else None
    def N(s, t): x = s.nxt.get(t.t); return s.by.get(x) if x is not None else None
    def delete_range(s, first, last):
        """unlink first..last (inclusive, forward order)"""
        p = s.prev.get(first.t); n = s.nxt.get(last.t)
        if p is not None: s.nxt[p] = n
        if n is not None: s.prev[n] = p
        t = first
        while t is not None:
            s.prev.pop(t.t, None); nx = s.nxt.pop(t.t, None)
            if t is last: break
            t = s.by.get(nx)
    def insert_after(s, a, new):
        s.fake += 1; new.t = s.fake; s.by[new.t] = new
        n = s.nxt.get(a.t); s.nxt[a.t] = new.t; s.prev[new.t] = a.t
        if n is not None: s.nxt[new.t] = n; s.prev[n] = new.t
        return new

def mklabel():
    t = T.__new__(T)
    for k in T.__slots__: setattr(t, k, None)
    t.op = 0; t.w8 = 0x1a; t.kind = 0x1a; t.real = 0; t.cnt = 0
    return t

class Sizes:
    def __init__(s, tmap):
        s.addr = {}; s.sig = {}
        for t, w in tmap.items():
            if w.get('size') is not None: s.addr[t] = (w['op'], w['size'])
        s.src = collections.Counter()
    def learn(s, t, n):
        s.sig.setdefault(sig(t), n)
    def __call__(s, t):
        if t.kind == 0x11:
            s.src['jump'] += 1; return 5 if t.cond == 0 else 6     # the size routine's jump sizes (see the calibration)
        k = sig(t)
        if k in s.sig: s.src['signature'] += 1; return s.sig[k]
        a = s.addr.get(t.t)
        if a and a[0] == t.op: s.src['emitted'] += 1; return a[1]
        s.src['unknown'] += 1; return None

# ---------------------------------------------------------------- 9.3b: two jumps to one label
def pair(g, A, B, sizes, Ot=True):
    """0x1073fef5: compare backwards from jumps A and B. Returns dict(n, stop_a, stop_b, kind, s, merged, swap)"""
    esi, edi = A, B; f24 = f14 = f20 = 0; f28 = f2c = None; n = 0
    while True:
        esi = g.P(esi); edi = g.P(edi)
        if esi is None or edi is None: break
        if not f24 and (esi.kind == 0xe or (esi.kind == 0x11 and (esi.cond or esi.op == 0x18b))): f24 = 1   # (+ 0x107401e3 split when both crossed labels: not modelled)
        while esi is not None and esi.labelish(): esi = g.P(esi); f14 = 1
        while edi is not None and edi.labelish(): edi = g.P(edi); f20 = 1
        if esi is None or edi is None: break
        if esi is B or edi is A: break
        if (esi.kind == 0x11 and esi.ujmp()) or esi.kind == 0x13: f28, f2c = esi, edi
        if not tuple_eq(esi, edi): break
        n += 1
    r = dict(n=n, stop_a=esi, stop_b=edi, f14=f14, f20=f20, merged=False, swap=False, s=None, why='')
    if n == 0: r['why'] = 'no instruction matched'; return r
    term = lambda t: t is not None and (t.ujmp() or t.kind == 0xf)
    if term(esi): r.update(merged=True, why="A's run is a whole block"); return r
    if term(edi): r.update(merged=True, swap=True, why="B's run is a whole block: swapped"); return r
    # both fallen into: run bytes from after A's stop up to A itself, stopping once 20 is reached
    tot = 0; t = g.N(esi) if esi is not None else None; unknown = False
    while t is not None:
        if t.real:
            z = sizes(t)
            if z is None: unknown = True; z = 0
            tot += z
        if t is A or tot >= THR: break
        t = g.N(t)
    s = tot + max(A.cnt, B.cnt); r['s'] = s; r['r'] = tot; r['unknown_size'] = unknown
    if s > THR:
        B.cnt = (s + B.cnt) if s + B.cnt > THR else THR; B.cnt &= 0xffff
        r.update(merged=True, why='s = %d > %d' % (s, THR)); return r
    if f28 is not None:
        r['stop_a'], r['stop_b'] = f28, f2c
        B.cnt = max(s + B.cnt, THR) & 0xffff
        r.update(merged=True, why='s = %d <= %d, merged up to the inner jump' % (s, THR)); return r
    r['why'] = 's = %d <= %d' % (s, THR); return r

def merge(g, A, B, r):
    """apply a 9.3b / 9.3a merge to the local graph: the deleted copy runs from after its stop to before its jump,
    a label is put after the surviving side's stop, the deleting jump now targets it (and leaves the list)"""
    if r['swap']: A, B = B, A; sa, sb = r['stop_b'], r['stop_a']
    else: sa, sb = r['stop_a'], r['stop_b']
    first = g.N(sa); last = g.P(A)
    if first is not None and last is not None and first is not A: g.delete_range(first, last)
    g.prev[A.t] = sa.t; g.nxt[sa.t] = A.t
    nb = g.N(sb)
    if nb is None or nb.kind != 0x1a: g.insert_after(sb, mklabel())
    return A    # the jump that left the list

def model_93b(refs, sizes):
    """0x1073d0c1 on one label: refs = [(mark, [jump, prev ..])] in list order. Returns the pairs in the order tried."""
    g = G(); nodes = []
    for mark, ts in refs:
        objs = g.add_walk(ts); j = objs[0]
        elig = j.kind == 0x11 and not j.cond and j.op != 0x18b
        nodes.append(dict(j=j, mark=0 if elig else 0xffffffff)); j.cnt = 0
    for o in g.by.values():
        if not hasattr(o, 'cnt'):
            try: o.cnt = 0
            except AttributeError: pass
    out = []; seq = 0
    while True:
        bi = next((i for i, x in enumerate(nodes) if x['mark'] != 0xffffffff), None)
        if bi is None: break
        seq += 1; Bn = nodes[bi]; restart = False; i = bi + 1
        while i < len(nodes):
            An = nodes[i]
            if An['mark'] >= seq: i += 1; continue
            r = pair(g, An['j'], Bn['j'], sizes); r['a'] = An['j'].t; r['b'] = Bn['j'].t; out.append(r)
            if not r['merged']: An['mark'] = seq; i += 1; continue
            gone = merge(g, An['j'], Bn['j'], r)
            nodes = [x for x in nodes if x['j'] is not gone]
            if r['swap']: restart = True; break
            bi = nodes.index(Bn); i = bi + 1
        if restart: continue
        Bn['mark'] = 0xffffffff
    return out

# ---------------------------------------------------------------- 9.3a: a jmp against the code that falls into its label
def model_93a(jside, lside, Ot=True):
    """0x1073d4a0: jside = [J, prev ..], lside = [L, prev ..]. Returns the matched count (merge iff > 0) and the stops"""
    if not jside or not lside:       # a walk the proxy could not read (W2b r71, synch "312"): nothing to replay
        return dict(n=0, stop_j=None, stop_l=None, label_crossed=0, unread=True)
    g = G(); J = g.add_walk(jside)[0]; L = g.add_walk(lside)[0]
    esi, edi = J, L; n = 0; f14 = 0
    while True:
        esi = g.P(esi); edi = g.P(edi)
        stop = False
        while esi is not None and esi.labelish():
            if esi is L: stop = True; break
            esi = g.P(esi); f14 = 1
        if stop or esi is None: break
        while edi is not None and edi.labelish(): edi = g.P(edi)
        if edi is None or edi is J: break
        if esi.kind == 0x11 and (esi.cond or esi.op == 0x18b) and Ot: break
        if not tuple_eq(esi, edi): break
        n += 1
    return dict(n=n, stop_j=esi, stop_l=edi, label_crossed=f14)

# ---------------------------------------------------------------- 9.4: block placement for one jmp
def model_94(J, blk, before, sizes, Ot=True):
    """0x10738b9f for one unconditional jmp J: blk = [L, next ..], before = [L, prev, ..].
    Returns 'none' (not a candidate), 'move', 'copy' or 'kept', with the size and the reason"""
    L = blk[0]; inner = False; term = None
    for t in blk[1:]:
        if t.op == 0x162: continue
        if t.real and not (0 < t.op < 0x144): term = t; break
        if 0xf <= t.kind <= 0x1a:
            k = t.kind
            if k in (0xf, 0x11, 0x13, 0x18): term = t; break
            if k == 0x1a: inner = True
        continue
    if term is None: return dict(res='unchanged', why='block longer than the walk (no copy, no move)')
    if term.kind == 0x18 or (term.real and not (0 < term.op < 0x144)) or term.kind == 0x13 or term.t == J.t:
        return dict(res='none', why='terminator %s' % ('end' if term.kind == 0x18 else 'switch' if term.kind == 0x13 else 'the jmp itself' if term.t == J.t else 'op %x' % term.op))
    if term.kind == 0x11:
        if term.cond or term.op == 0x18b: return dict(res='none', why='ends in a conditional jump')
        if term.tgt == L.lab: return dict(res='none', why='jumps to itself')
    prev = None
    for t in before[1:]:
        if t.real or t.kind == 0x1a: prev = t; break
        if t.kind == 0x19: break
    if not inner and prev is not None and prev.kind == 0x11 and prev.ujmp() and prev.tgt != L.lab:
        return dict(res='move', why='nothing falls into L (the tuple before it is a jmp)', inner=inner, prev=prev)
    tot = 0; unknown = False
    for t in blk[1:]:
        if t.real:
            z = sizes(t)
            if z is None: unknown = True; z = 0
            tot += z
        if t is term or tot > THR: break
    why = 'inner label' if inner else 'falls into L (before it: %s)' % ('label' if prev is not None and prev.kind == 0x1a else 'jcc' if prev is not None and prev.kind == 0x11 else 'instruction' if prev is not None else 'block start')
    return dict(res='copy' if tot <= THR else 'kept', size=tot, why=why, unknown_size=unknown, inner=inner, prev=prev)

# ---------------------------------------------------------------- calibration against the trace
def calls(ev):
    """group the trace into calls: ('93b', x3b values, [traced pairs]), ('93a', ..), ('94', ..)"""
    out = []; cur = None; p = None
    for name, v in ev:
        if name == 'x3b': cur = dict(kind='93b', lab=v[1], refs=walk(v[2]), pairs=[]); out.append(cur); p = None
        elif name == 'x3a': cur = dict(kind='93a', j=v[0], jside=walk(v[1]), lside=walk(v[2]), res=None); out.append(cur)
        elif name == 'x94': cur = dict(kind='94', j=v[0], blk=walk(v[1]), before=walk(v[2]), res=None); out.append(cur)
        elif cur is None: continue
        elif cur['kind'] == '93b':
            if name == 'xjp': p = dict(a=v[0], b=v[1], n=None, s=None, swap=False, res=None, sizes=[]); cur['pairs'].append(p)
            elif p is None: continue
            elif name == 'xjm': p['n'] = v[0]; p['pa'] = v[1]; p['pb'] = v[2]
            elif name == 'xjs': p['s'] = v[0]
            elif name == 'xjw': p['swap'] = True
            elif name == 'xsz': p['sizes'].append((v[0], v[1]))
            elif name == 'xjr': p['res'] = v[0]
        elif cur['kind'] == '93a':
            if name == 'xfe': cur['n'] = v[0]
            elif name == 'xja': cur['res'] = 1
        elif cur['kind'] == '94':
            if name == 'plnm': cur['inner'] = v[1]; cur['prevk'] = (v[3] or 0) & 0xff
            elif name == 'plsz': cur['size'] = VT.s32(v[1]); cur['res'] = 'copy' if VT.s32(v[1]) <= v[2] else 'kept'
            elif name == 'plmv': cur['res'] = 'move'; cur['first'] = v[2]
            elif name == 'plcl' and 'first' not in cur: cur['first'] = v[0]
            elif name == 'x9z': cur.setdefault('sizes', []).append((v[0], v[1]))
    return out

def calibrate(ev, tmap, verbose=False):
    sizes = Sizes(tmap); cs = calls(ev); st = collections.Counter(); bad = []
    # sizes the compiler itself summed (xsz) teach the signature table
    for c in cs:
        if c['kind'] != '93b': continue
        by = {}
        for mark, ts in c['refs']:
            for t in ts: by.setdefault(t.t, t)
        for p in c['pairs']:
            for t, z in p['sizes']:
                if t in by: sizes.learn(by[t], z)
    for c in cs:
        if c['kind'] != '93b' or not c['pairs']: continue
        st['93b calls'] += 1
        got = model_93b(c['refs'], sizes)
        tr = [(p['a'], p['b'], p['n'], bool(p['res']), p['swap'], p['s']) for p in c['pairs']]
        md = [(r['a'], r['b'], r['n'], r['merged'], r['swap'], r['s'] if r['n'] and not (r['why'].startswith(('A', 'B'))) else None) for r in got]
        trs = [(a, b, n, m, w, s if s is not None and n else None) for a, b, n, m, w, s in tr]
        st['93b pairs traced'] += len(tr)
        ok = 0
        for x, y in zip(trs, md):
            if x == y: ok += 1
            else: break
        st['93b pairs modelled (prefix agreement)'] += ok
        if ok == len(trs) == len(md): st['93b calls exact'] += 1
        else: bad.append(('93b', 'L%x' % (c['lab'] or 0), ok, trs[ok:ok + 2], md[ok:ok + 2]))
    for c in cs:
        if c['kind'] != '94': continue
        by = {t.t: t for t in c['blk']}
        for t, z in c.get('sizes', []):
            if t in by: sizes.learn(by[t], z)
    for c in cs:
        if c['kind'] == '93a':
            if not c.get('jside') or not c.get('lside'):
                st['93a unread walks'] += 1; continue
            st['93a calls'] += 1
            r = model_93a(c['jside'], c['lside'])
            if r['n'] == (c.get('n') or 0): st['93a exact'] += 1
            else: bad.append(('93a', '%x' % c['j'], 'traced n=%s' % c.get('n'), 'model n=%d' % r['n']))
        elif c['kind'] == '94':
            if not c['blk']: continue
            st['9.4 jumps'] += 1
            r = model_94(_jt(c), c['blk'], c['before'], sizes)
            tr = c.get('res') or 'none'
            if r['res'] == 'unchanged' and tr in ('none', 'kept'): st['9.4 exact'] += 1
            elif r['res'] == tr and (tr != 'copy' or r.get('size') == c.get('size')) and (tr != 'kept' or r.get('size', 0) > THR): st['9.4 exact'] += 1
            else: bad.append(('9.4', '%x' % c['j'], 'traced %s %s' % (tr, c.get('size')), 'model %s %s (%s)' % (r['res'], r.get('size'), r['why'])))
    st.update({'size ' + k: v for k, v in sizes.src.items()})
    return st, bad

def _jt(c):
    j = T.__new__(T)
    for k in T.__slots__: setattr(j, k, None)
    j.t = c['j']; return j

def merges(ev, tmap, lst, lines=None):
    """readable account of every merge: per 9.3b label the list order (with each jump's final offset and line) and
    which copy survived and why; per 9.3a merge the jmp and the fall-through side"""
    sizes = Sizes(tmap); out = []
    W = lambda t: VT.where(t, tmap, lst)
    def ln(t):
        w = tmap.get(t)
        return (lst or {}).get('lines', {}).get(w['off'], ('?', ''))[0] if w else None
    for c in calls(ev):
        if c['kind'] == '93b' and any(p['res'] for p in c['pairs']):
            if lines and not any(ln(m[1][0].t) in lines for m in c['refs'] if m[1]): continue
            out.append('9.3b L%x, list order (head first):' % (c['lab'] or 0))
            for i, (mark, ts) in enumerate(c['refs']):
                if ts: out.append('   %2d %s %s' % (i, 'jmp' if ts[0].ujmp() else 'k%x' % ts[0].kind if ts[0].kind != 0x11 else 'jcc', W(ts[0].t)))
            for r in model_93b(c['refs'], sizes):
                if r['merged']:
                    keep, gone = (r['a'], r['b']) if r['swap'] else (r['b'], r['a'])
                    out.append('   merged %d: kept the copy before %s; deleted the copy before %s (%s)' % (r['n'], W(keep), W(gone), r['why']))
        elif c['kind'] == '93a' and c.get('res'):
            if lines and ln(c['j']) not in lines: continue
            out.append('9.3a %d merged: jmp %s into the fall-through copy before its label' % (c.get('n') or 0, W(c['j'])))
    return out

# ---------------------------------------------------------------- the inverse: image layout -> required decisions
def inverse(ev, tmap, lst, obj, srcpath, addr):
    """align our object with the image (fe) and, at every jump our branch optimiser touched, state what the image's
    layout says the compiler decided there and which tuple-level fact must have differed for that decision"""
    sys.path.insert(0, os.path.dirname(os.path.dirname(HERE)))
    import fe
    from match_recovery.pe_coff import Coff
    res = fe.evaluate(Coff(open(obj, 'rb').read()), open(srcpath, errors='replace').read(), addr)
    if 'error' in res: return ['fe: ' + res['error']]
    lo = res['lo']; o2c = {}; c2row = {}
    for i, (k, o, c) in enumerate(res['rows']):
        if c is not None: c2row[c[0]] = (k, o, c)
        # a row that differs only in its frame slot is the same instruction for jump targets (fe.slot_norm, w1h r120)
        if o is not None and c is not None and (k != '!!' or fe.slot_norm(o[1]) == fe.slot_norm(c[1])): o2c[o[0]] = c[0]
    sizes = Sizes(tmap); cs = calls(ev); out = []
    for c in cs:
        for t, z in c.get('sizes', []): pass
    # sizes the compiler summed, as in calibrate()
    for c in cs:
        if c['kind'] == '93b':
            by = {}
            for mark, ts in c['refs']:
                for t in ts: by.setdefault(t.t, t)
            for p in c['pairs']:
                for t, z in p['sizes']:
                    if t in by: sizes.learn(by[t], z)
        elif c['kind'] == '94':
            by = {t.t: t for t in c['blk']}
            for t, z in c.get('sizes', []):
                if t in by: sizes.learn(by[t], z)
    def off(t):
        w = tmap.get(t); return w['off'] if w and w.get('off') is not None else None
    def ln(o):
        return (lst or {}).get('lines', {}).get(o, ('?', ''))[0]
    O = sorted((o for k, o, c in res['rows'] if o is not None), key=lambda x: x[0]); oi = {o[0]: i for i, o in enumerate(O)}
    corder = [(i, c[0]) for i, (k, o, c) in enumerate(res['rows']) if c is not None]; cidx = {c: i for i, c in corder}
    def img(o):
        """the image instruction at our offset o, read as: the image instruction that follows the image partner of
        the last aligned instruction of ours before o (LCS alignment pairs a copied block with its host otherwise)"""
        i = cidx.get(o)
        if i is None: return None
        for j in range(i - 1, -1, -1):
            k, oo, cc = res['rows'][j]
            if k != '!!' and oo is not None and cc is not None:
                n = oi.get(oo[0])
                return O[n + 1] if n is not None and n + 1 < len(O) else None
        return None
    isjmp = lambda o: o is not None and o[1].split()[0] == 'jmp'
    def same_target(it, ct):
        """the image jump target it (image offset) and ours ct (our offset) are the same block: ct is it's aligned
        partner, or ct starts a run of ours-only rows that ends at that partner (instructions ours inserts at the
        block head, e.g. a reload, shift every jump into the block; w7 r2)"""
        if it is None or ct is None: return False
        p = o2c.get(it)
        if p == ct: return True
        i = cidx.get(ct)
        if i is not None and p is not None:
            for k, oo, cc in res['rows'][i:]:
                if cc is None: continue
                if cc[0] == p: return True
                if oo is not None: break
        return False
    C_ = sorted((c for k, o, c in res['rows'] if c is not None), key=lambda x: x[0]); ci = {c[0]: i for i, c in enumerate(C_)}
    REG = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?bp)\b')
    shape = lambda t: REG.sub('R', fe.slot_norm(t))
    def kept_tail(io, co, n):
        """the image still has the run of n instructions before its jmp (image offset io) that ours keeps before its
        jmp (our offset co), up to frame slots and registers: the image did not delete the tail, so its jump is no
        cross-jump, whatever its target row looks like (a slot, register or reload difference in the target block,
        or the same block placed elsewhere; w1h r120)"""
        i, j = oi.get(io), ci.get(co)
        if i is None or j is None or i < n or j < n: return False
        return [shape(x[1]) for x in O[i - n:i]] == [shape(x[1]) for x in C_[j - n:j]]
    def same_block(it, ct, n=6):
        """the image target it and ours ct start the same block placed or loaded differently: the first n
        instructions have the same shapes as a multiset (frame slots and registers masked, so a scheduling swap or
        a reload moved between the edges and the block head still matches; order_veh's `done`, go_to's L2613 join).
        Not for the `different hosts` test: two merge hosts hold identical tails by definition (w1h r120)"""
        i, j = oi.get(it), ci.get(ct)
        if i is None or j is None: return False
        return sorted(shape(x[1]) for x in O[i:i + n]) == sorted(shape(x[1]) for x in C_[j:j + n])
    seen = set()
    for c in cs:
        if c['kind'] != '94' or not c['blk']: continue
        r = model_94(_jt(c), c['blk'], c['before'], sizes); tr = c.get('res') or 'none'
        if tr in ('copy', 'move'):
            o = off(c.get('first')) if c.get('first') else None
            if o is None or o in seen: continue
            im = img(o)
            if isjmp(im):
                seen.add(o)
                if tr == 'copy':
                    need = THR + 1 - (c.get('size') or 0)
                    out.append((lo + im[0], 'image %x `%s`: the image keeps this jmp, ours copies its target block here (9.4 copy, line %s; estimated %d bytes <= 20). '
                        'For the image the block was not copyable when 9.4 ran: at least %d more estimated bytes in it (instructions the peephole removed later count), '
                        'or it did not end in an unconditional jmp/ret (a jcc, a switch, the end), or the jmp was not a candidate (op 0x18b, flag +9 bit 3). '
                        'A move was not possible either way: %s.' % (lo + im[0], im[1], ln(o), c.get('size') or 0, need, r.get('why', ''))))
                else:
                    out.append((lo + im[0], 'image %x `%s`: the image keeps this jmp, ours moves its target block here (9.4 move, line %s: nothing falls into the label and it has no inner label). '
                        'For the image: code fell into the label (the tuple before it was not an unconditional jmp), or the block had an inner label, or it was copied by size (<= 20) and then ...; '
                        'check the image for a label inside the block or a fall-in.' % (lo + im[0], im[1], ln(o))))
        elif tr in ('kept', 'none'):
            o = off(c['j'])
            if o is None or o in seen: continue
            im = img(o)
            first = next((t for t in c['blk'][1:] if t.real), None)
            fo = off(first.t) if first is not None else None
            ftext = c2row[fo][2][1] if fo is not None and fo in c2row else None
            if im is not None and not isjmp(im) and ftext is not None and im[1] == ftext:
                seen.add(o)
                why = ('estimated %d bytes > 20' % c['size']) if tr == 'kept' else r.get('why', 'not a candidate')
                out.append((lo + im[0], 'image %x `%s`: ours keeps `jmp` here (line %s; 9.4 %s: %s); the image has code instead, so its 9.4 copied or moved the block: '
                    'copy needs <= 20 estimated bytes (ours %s), move needs no inner label and no fall-in.' % (lo + im[0], im[1], ln(o), tr, why, c.get('size'))))
    for c in cs:
        if c['kind'] != '93b' or not any(p['res'] for p in c['pairs']) and not c['pairs']: continue
        for r in model_93b(c['refs'], sizes):
            A, B = (r['b'], r['a']) if r['swap'] else (r['a'], r['b'])
            # a jump still emitted in its own block (a deleted tuple's address can be reused by a 9.4 clone)
            jo = lambda t, blk: off(t) if (tmap.get(t) or {}).get('text', '').split()[:1] == ['jmp'] and (tmap[t].get('blk') == blk) else None
            JT = {ts[0].t: ts[0] for m, ts in c['refs'] if ts}
            oa, ob = jo(A, (JT[A].w10 or 0) & 0xffff), jo(B, (JT[B].w10 or 0) & 0xffff)
            if oa is None or oa in seen: continue
            im = img(oa); row = c2row.get(oa)
            if r['merged']:
                if im is not None and not isjmp(im):
                    seen.add(oa)
                    out.append((lo + im[0], 'image %x `%s`: ours deletes the tail before this jmp (line %s) and jumps into the copy before line %s (9.3b, %s). '
                        'The image keeps a copy here: the pair was refused there (run bytes + counter <= 20 and no whole block), or the roles were the other way '
                        '(this jump was the list head B, or the other run was a whole block, so the other copy was deleted).' % (lo + im[0], im[1], ln(oa), ln(ob) if ob is not None else '?', r['why'])))
                elif isjmp(im) and im[3] is not None and row and row[2][3] is not None and not same_target(im[3], row[2][3]):
                    seen.add(oa)
                    out.append((lo + im[0], 'image %x `%s`: both merge here but to different hosts: ours keeps the copy before line %s (%s). The image\'s host is %s. '
                        'The kept copy is list head B (the most recently added reference: in descending layout order for references made by the reader, '
                        'a retargeted jump goes first) unless the other run is a whole block.' % (lo + im[0], im[1], ln(ob) if ob is not None else '?', r['why'],
                        '%x' % (lo + im[3]) if im[3] is not None else '?')))
            elif r['n'] and r.get('s') is not None:
                if isjmp(im) and row and row[0] in ('!>', '!!') and not same_target(im[3], row[2][3]) and not kept_tail(im[0], row[2][0], r['n']) and not same_block(im[3], row[2][3]):
                    seen.add(oa)
                    out.append((lo + im[0], 'image %x `%s`: the image cross-jumps here; ours refuses the pair with line %s (%s, run of %d). '
                        'The image needs s > 20: %d more estimated bytes in the identical run, or a counter from an earlier merge into the same jump.' %
                        (lo + im[0], im[1], ln(ob) if ob is not None else '?', r['why'], r['n'], THR + 1 - r['s'])))
    out.sort()
    return ['%s' % t for a, t in out]

def run(scratch, unit, addr, src=None, tag=None, file=None, flags=None):
    a = types.SimpleNamespace(file=file, func=addr, unit=unit, flags=flags or '', sp3=False, vc5=False, refs=False)
    work = scratch + '/trace'; os.makedirs(work, exist_ok=True)
    tag = tag or 'xjm_' + re.sub(r'\W', '', addr)[:24]
    if not os.environ.get('XJ_REUSE'): VT.run_trace(a, scratch, work, src, tag, HOOKS)
    else:
        lt = {}
        name = (VT.decorated(open(src or VT.ROOT + '/' + unit, errors='replace').read(), int(addr, 16)) if not file else
                next(l.split()[0] for l in open('%s/%s.asm' % (work, tag), errors='replace') if l.split()[1:3] == ['PROC', 'NEAR'] and addr in l.split()[0]))
        VT.report.lst = dict(lines=VT.listing_lines('%s/%s.asm' % (work, tag), name, lt), text=lt)
    ev = VT.parse('%s/%s.log' % (work, tag))
    tmap, labs = VT.emission(ev, VT.report.lst)
    return ev, tmap

def exact_functions(unit):
    """(address, start, end) of every BYTE_EXACT function of a unit (its ORIGINAL markers)"""
    out = []
    for l in open(os.path.join(VT.MAIN, unit), errors='replace'):
        m = re.search(r'// ORIGINAL: 0x([0-9A-F]{8}) \S+ 0x([0-9A-Fa-f]+)-0x([0-9A-Fa-f]+)\S* (.*)', l)
        if m and 'BYTE_EXACT' in m.group(4): out.append((int(m.group(1), 16), int(m.group(2), 16), int(m.group(3), 16)))
    return out

def image_jumps(lo, hi):
    """unconditional jumps in the image span (a cheap screen for functions that exercise 9.3/9.4)"""
    sys.path.insert(0, os.path.dirname(os.path.dirname(HERE)))
    import fe
    return sum(1 for off, t, sz, tg in fe.imgdis(lo, hi) if t.split()[0] == 'jmp')

def corpus(scratch, units, out, maximum, minjumps):
    done = set()
    if os.path.exists(out):
        for l in open(out): done.add(json.loads(l)['addr'])
    todo = []
    for u in units:
        for addr, lo, hi in exact_functions(u):
            if '%08X' % addr in done: continue
            n = image_jumps(lo, hi)
            if n >= minjumps: todo.append((n, u, addr))
    todo.sort(key=lambda x: -x[0])
    for n, u, addr in todo[:maximum]:
        rec = dict(addr='%08X' % addr, unit=u, jumps=n)
        try:
            ev, tmap = run(scratch, u, '0x%08X' % addr, tag='xjc')
            st, bad = calibrate(ev, tmap)
            rec['stats'] = dict(st); rec['bad'] = [list(map(str, b)) for b in bad[:6]]
        except SystemExit as e: rec['error'] = str(e)[:300]
        except Exception as e: rec['error'] = '%s: %s' % (type(e).__name__, str(e)[:300])
        with open(out, 'a') as f: f.write(json.dumps(rec) + '\n')
        print(rec['addr'], u, rec.get('error') or ' '.join('%s=%d' % (k, v) for k, v in rec['stats'].items() if not k.startswith('size')), flush=True)

def summary(path):
    tot = collections.Counter(); fns = 0; errs = 0
    for l in open(path):
        r = json.loads(l)
        if 'error' in r: errs += 1; continue
        fns += 1; tot.update(r['stats'])
    print('%d functions (%d errors)' % (fns, errs))
    for k, v in sorted(tot.items()): print('  %-40s %d' % (k, v))

if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?'); ap.add_argument('--src')
    ap.add_argument('--show', type=int, default=8); ap.add_argument('--corpus'); ap.add_argument('--json'); ap.add_argument('--max', type=int, default=40)
    ap.add_argument('--min-jumps', type=int, default=3); ap.add_argument('--summary')
    ap.add_argument('--inverse', action='store_true', help='align with the image and state the decisions the image needs')
    ap.add_argument('--file', help='trace a probe source: the positional unit is then the decorated-name substring')
    ap.add_argument('--flags', default='/GX /DNDEBUG -MT /Og /Ot /Gs /Gy /Ob2 /Oy- /W4')
    ap.add_argument('--merges', nargs='?', const='', help='print every merge (optionally only those whose jumps are on these source lines, comma separated)')
    a = ap.parse_args()
    if a.summary: summary(a.summary); sys.exit(0)
    if a.corpus: corpus(os.path.abspath(a.scratch), a.corpus.split(','), a.json, a.max, a.min_jumps); sys.exit(0)
    if a.file: ev, tmap = run(os.path.abspath(a.scratch), None, a.unit, None, tag='xjf', file=a.file, flags=a.flags)
    else: ev, tmap = run(os.path.abspath(a.scratch), a.unit, a.addr, a.src)
    if a.inverse:
        tag = 'xjf' if a.file else 'xjm_' + re.sub(r'\W', '', a.addr)[:24]
        work = os.path.abspath(a.scratch) + '/trace'
        print('\n'.join(inverse(ev, tmap, VT.report.lst, '%s/%s.obj' % (work, tag), a.src or os.path.join(VT.ROOT, a.unit), int(a.addr, 16))))
    if a.merges is not None:
        L = set(int(x) for x in a.merges.split(',') if x) if a.merges else None
        print('\n'.join(merges(ev, tmap, VT.report.lst, L)))
    st, bad = calibrate(ev, tmap)
    for k, v in st.items(): print('%-40s %d' % (k, v))
    for b in bad[:a.show]: print(b)
