#!/usr/bin/env python3
"""c5match.py: carry vc6trace hooks from the VC6 RTM C2.DLL into the VC5 SP3 C2.EXE (Caviar units), round 30.

The VC5 back end is VC6's predecessor built by an older compiler: block order, registers, stack offsets, some struct
offsets and the tuple opcodes differ, so c2match.py's whole-image n-grams find only 36 of the hooks. This matches at
function level first, then places each hook inside its matched function:

  functions  n-gram entry matches (c2match) as seeds, then call-graph propagation: the call sequences of two matched
             functions are aligned (callee = its match, or a size class) and aligned unmatched callees pair up, as do
             two sole unmatched callers; plus the hand seeds below (the colourer's pieces, read from the code)
  hooks      inside the matched pair, the hook's instruction with registers and esp/ebp offsets masked is looked up as
             a unique window (6..20 instructions) anywhere in the other body (block order differs), else the LCS
             alignment; the expression is re-voted from the paired neighbours' operands (registers, [esp+n])

  uv run python c5match.py hooks [--ctx N]        every tracer hook: owner pair, VC5 address, voted expression, context
  uv run python c5match.py ctx <rtm-rva> <vc5-rva> [before [after]]   two listings side by side
  uv run python c5match.py func <rtm-rva>...      matched VC5 function of RTM functions

The output is a proposal: vc5_map.json holds only hand-checked entries (each read against the side-by-side code;
see README "VC5 (round 30)"). Images: ~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL, ~/.cache/opensmacx/toolchain/vc5sp3/BIN/C2.EXE (read only)."""
import sys, os, re, bisect, difflib, collections, pickle, json
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '../vc6alloc'))
import c2db, c2match
RTM = os.path.expanduser('~/.cache/opensmacx/toolchain/vc6/BIN/C2.DLL'); VC5 = os.path.expanduser('~/.cache/opensmacx/toolchain/vc5sp3/BIN/C2.EXE')
SEEDS = {0x20610: 0x16e6a, 0x1431d: 0xee1d, 0x159af: 0x1a985, 0x16715: 0x1b785, 0x169c9: 0x1ba2b, 0x2159b: 0x1beb8,
         0x15308: 0x1a6f8, 0x3f2b7: 0x33c72}   # serving loop, weight pass, range/choose, scores, commit, splits, emission walk
R32 = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx', 'cx': 'ecx',
       'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp'}
REG = re.compile(r'\b(e[abcd]x|e[sd]i|ebp|esp|[abcd][lhx]|si|di|bp)\b')
def norm(m, o):
    if m == 'call' or m.startswith('j'): return m
    o = re.sub(r'0x[0-9a-f]{5,}', '#', o); o = re.sub(r'(esp|ebp)( [+-] 0x[0-9a-f]+)?\]', 'S]', o)
    return m + ' ' + REG.sub('r', o)
def callees(db, f):
    return [int(o, 16) for x in (db.bodies.get(f) or []) for _, m, o in [db.ins[x]] if m == 'call' and o.startswith('0x')]
def feat(db, f):
    n = len(db.bodies.get(f) or ()); return 0 if n < 8 else 1 if n < 20 else 2 if n < 60 else 3 if n < 200 else 4
def callers(db, f): return sorted({o for c in db.calls.get(f, ()) for o in db.owner.get(c, []) if o in db.calls})
def match_functions(A, B):
    cache = os.path.join(c2db.CACHE, 'c5match.%s.%s.pkl' % (c2db._key(RTM), c2db._key(VC5)))
    if os.path.exists(cache): return pickle.load(open(cache, 'rb'))
    m = {}
    ia = c2match.Img.__new__(c2match.Img); ib = c2match.Img.__new__(c2match.Img)
    for img, db in ((ia, A), (ib, B)):
        img.db = db; img.ia = db.ia; img.n = [c2match.norm(*db.ins[a][1:]) for a in db.ia]; img.base = db.pe.base
    idx = {}
    for k in (6, 8, 12, 16):
        d = idx[k] = {}
        for i in range(len(ib.ia)):
            for back in (0, k // 2):
                g = ib.gram(i + back, k, back)
                if g is not None: d.setdefault((back, g), []).append(ib.ia[i + back])
    for f in A.starts:
        t = c2match.locate(ia, ib, idx, f)
        if t is not None and t in B.bodies: m[f] = t
    cnt = collections.Counter(m.values()); m = {a: b for a, b in m.items() if cnt[b] == 1}
    for a, b in SEEDS.items():
        fa, fb = A.pe.base + a, B.pe.base + b
        for k in [k for k, v in m.items() if v == fb]: del m[k]
        m[fa] = fb
    for _ in range(30):
        inv = {b: a for a, b in m.items()}; new = collections.defaultdict(set)
        for fa, fb in list(m.items()):
            ca, cb = callees(A, fa), callees(B, fb)
            la = [('M%x' % m[c]) if c in m else ('?%d' % feat(A, c)) for c in ca]
            lb = [('M%x' % c) if c in inv else ('?%d' % feat(B, c)) for c in cb]
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, la, lb, autojunk=False).get_opcodes():
                if tag in ('equal', 'replace') and i2 - i1 == j2 - j1:
                    for k in range(i2 - i1):
                        a, b = ca[i1 + k], cb[j1 + k]
                        if a not in m and b not in inv and abs(feat(A, a) - feat(B, b)) <= 1: new[a].add(b)
            pa = [c for c in callers(A, fa) if c not in m]; pb = [c for c in callers(B, fb) if c not in inv]
            if len(pa) == 1 and len(pb) == 1 and abs(feat(A, pa[0]) - feat(B, pb[0])) <= 1: new[pa[0]].add(pb[0])
        add = {a: next(iter(s)) for a, s in new.items() if len(s) == 1}
        c2 = collections.Counter(add.values()); add = {a: b for a, b in add.items() if c2[b] == 1}
        if not add: break
        m.update(add)
    pickle.dump(m, open(cache, 'wb')); return m
def toks(o):
    out = []
    for op in [x.strip() for x in o.split(',')]:
        mm = re.search(r'\[(\w+)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]', op)
        if mm and mm.group(1) == 'esp': out.append(('stk', (int(mm.group(3), 0) if mm.group(3) else 0) * (-1 if mm.group(2) == '-' else 1)))
        elif mm and REG.fullmatch(mm.group(1)): out.append(('mem', R32.get(mm.group(1), mm.group(1))))
        elif REG.fullmatch(op): out.append(('reg', R32.get(op, op)))
        else: out.append(('x', None))
    return out
class Pair:
    def __init__(s, A, B, fa, fb):
        s.A, s.B = A, B; s.ba = A.bodies.get(fa) or A.body(fa); s.bb = B.bodies.get(fb) or B.body(fb)
        s.na = [norm(*A.ins[a][1:]) for a in s.ba]; s.nb = [norm(*B.ins[b][1:]) for b in s.bb]
        sm = difflib.SequenceMatcher(None, s.na, s.nb, autojunk=False); s.ratio = sm.ratio(); s.mp = {}
        for i, j, n in sm.get_matching_blocks():
            for k in range(n): s.mp[i + k] = j + k
    def locate(s, va):
        if va not in s.ba: return None, 'not in body'
        i = s.ba.index(va)
        if i == 0: s.mp[0] = 0; return s.bb[0], 'entry'
        for k in (6, 8, 10, 14, 20):
            for back in (0, k // 2, k - 1, 1, 2):
                lo = i - back
                if lo < 0 or lo + k > len(s.na): continue
                g = s.na[lo:lo + k]; hits = [j for j in range(len(s.nb) - k + 1) if s.nb[j:j + k] == g]
                if len(hits) == 1:
                    j = hits[0] + back; a, b = i, j
                    while a >= 0 and b >= 0 and s.na[a] == s.nb[b]: s.mp[a] = b; a -= 1; b -= 1
                    a, b = i + 1, j + 1
                    while a < len(s.na) and b < len(s.nb) and s.na[a] == s.nb[b]: s.mp[a] = b; a += 1; b += 1
                    return s.bb[j], 'window %d' % k
        return (s.bb[s.mp[i]], 'lcs') if i in s.mp else (None, 'unaligned')
    def translate(s, va, expr, win=8):
        i = s.ba.index(va); v = collections.defaultdict(collections.Counter)
        for k in range(max(0, i - win), min(len(s.ba), i + win + 1)):
            if k not in s.mp: continue
            w = win + 1 - abs(k - i) + (2 if k <= i else 0); ia = s.A.ins[s.ba[k]]; ib = s.B.ins[s.bb[s.mp[k]]]
            ta, tb = toks(ia[2]), toks(ib[2])
            if len(ta) == len(tb):
                for x, y in zip(ta, tb):
                    if x[0] == y[0] != 'x': v[x][y[1]] += w
        bad = []
        def best(key):
            c = v.get(key); return c.most_common(1)[0][0] if c else None
        def stk(mo):
            off = int(mo.group(1) or '0', 16); b = best(('stk', off))
            if b is None: bad.append('esp+%x' % off); return mo.group(0)
            return '[esp+%x]' % b if b else '[esp]'
        e = re.sub(r'\[esp(?:\+([0-9a-f]+))?\]', stk, expr)
        def reg(mo):
            r = mo.group(0); b = best(('reg', r)) or best(('mem', r))
            if b is None: bad.append(r); return r
            return b
        return re.sub(r'\be(?:[abcd]x|[sd]i|bp)\b', reg, e), bad
def side(A, B, ra, rb, n, m):
    def lines(db, va):
        i = bisect.bisect_left(db.ia, va)
        return ['%s%05x %s %s' % ('>' if x == va else ' ', x - db.pe.base, db.ins[x][1], db.ins[x][2]) for x in db.ia[max(0, i - n):i + m + 1]]
    L = lines(A, A.pe.base + ra); R = lines(B, B.pe.base + rb) if rb is not None else []
    return ['%-58s | %s' % (L[k] if k < len(L) else '', R[k] if k < len(R) else '') for k in range(max(len(L), len(R)))]
def main():
    a = sys.argv[1:]
    if not a: sys.exit(__doc__)
    A = c2db.load(RTM); B = c2db.load(VC5)
    if a[0] == 'ctx':
        print('\n'.join(side(A, B, int(a[1], 16), int(a[2], 16) if a[2] != '-' else None, int(a[3]) if len(a) > 3 else 8, int(a[4]) if len(a) > 4 else 8))); return
    m = match_functions(A, B)
    if a[0] == 'func':
        for r in a[1:]:
            f = A.pe.base + int(r, 16); print('%s -> %s' % (r, '%x' % (m[f] - B.pe.base) if f in m else '-')); return
    if a[0] == 'hooks':
        ctx = int(a[a.index('--ctx') + 1]) if '--ctx' in a else 0
        import vc6trace, idsim, resplit, reginverse
        hooks = [(n, r, e) for n, r, _, e in vc6trace.HOOKS]
        for h in idsim.HOOKS + reginverse.REFOLD_HOOKS + resplit.MARKER_HOOKS:
            n, r, f, e = (h.split(' ', 3) + [''])[:4]; hooks.append((n, int(r, 16), e))
        checked = json.load(open(HERE + '/vc5_map.json'))['hooks']; pairs = {}
        print('%d of %d RTM functions matched; %d hooks hand-checked in vc5_map.json' % (len(m), len(A.starts), len(checked)))
        for n, r, e in hooks:
            va = A.pe.base + r; res = None
            for fa in A.owner.get(va, []):
                if fa not in m: continue
                P = pairs.get(fa) or pairs.setdefault(fa, Pair(A, B, fa, m[fa])); t, how = P.locate(va)
                ex, bad = P.translate(va, e) if t else ('', [])
                res = (fa, m[fa], P.ratio, t, how, ex, bad); break
            c = checked.get('%x' % r)
            if res is None: print('%-8s %05x  owner %s: no matched function%s' % (n, r, ' '.join('%x' % (o - A.pe.base) for o in A.owner.get(va, [])[:2]), '  [checked %s]' % c['to'] if c else '')); continue
            fa, fb, ratio, t, how, ex, bad = res
            print('%-8s %05x  %s  [%x -> %x, %.2f] %s%s%s' % (n, r, '%05x' % (t - B.pe.base) if t else '?    ', fa - A.pe.base, fb - B.pe.base, ratio, how,
                  ('  unvoted: ' + ','.join(bad)) if bad else '', ('  [checked %s %s]' % (c['to'], 'same' if t and int(c['to'], 16) == t - B.pe.base else 'DIFFERS')) if c else ''))
            if t and not c: print('           %s\n        -> %s' % (e, ex))
            if ctx: print('\n'.join('           ' + l for l in side(A, B, r, (t - B.pe.base) if t else None, ctx, ctx)))
        return
    sys.exit(__doc__)
if __name__ == '__main__': main()
