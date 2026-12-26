#!/usr/bin/env python3
"""shapeinv.py: the image's shape rows read back to the decision that differs (w4c r94, BACKEND 103).

The census's G5 class ("every replay target agrees; the residue is a shape row") is what is left after the
served pieces' registers agree. This tool takes each differing hunk of the fe alignment and asks, in order,
which of these explains it on its own (the first that does wins, so each hunk gets one reading):

  order      the same instructions in another order inside the hunk                -> scheduler (vc6sched)
  operands   equal after sorting commutative operands ([a+b], add/imul/and/or/xor/cmp-free pairs, lea bases)
             -> operand order / instruction selection (BACKEND 79; census G11)
  regs       equal under one register renaming (32-bit families, byte halves follow) -> the named registers'
             pieces (a temporary: regasg round robin, G4; a piece: deltasearch --target)
  slots      equal once frame offsets are renamed                                 -> frame layout (slotpack)
  presence   instructions on one side only, after the renamings above. Each is read as:
               reload   a load from a frame home or a spilled global   (a piece split: where its load goes)
               spill    a store to a frame home                          (the piece's definition spilled)
               copy     mov reg, reg                                     (a copy the coalescer kept)
               const    a constant materialised in a register (mov r, imm / xor r, r / or r, -1) against an
                        immediate operand on the other side             (the constant's web: served or not)
               other    anything else
             With --reload LOG (reloadmodel.py trace of the same source) every load of ours in a presence hunk is
             matched to the reload creator that made it (edge B<-P / first-use / after a call / block end, its
             piece and epoch), and the image-only loads are named by home with the nearest decision of ours.

    shapeinv.py UNIT 0xADDR [--src ALT.cpp] [--reload LOG] [--json OUT]      (lane: FE_PFX_BASE)

The readings are rule-of-thumb triage over the alignment, not a replay: a hunk that needs two of them (e.g.
regs and order) is reported with both, and the first in the list above is its class.
"""
import sys, os, re, json, argparse, itertools, collections
H = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(os.path.dirname(H))
sys.path.insert(0, TOOLS)
sys.path.insert(0, H)

FAM = {}
for r32, r16, lo, hi in (('eax', 'ax', 'al', 'ah'), ('ecx', 'cx', 'cl', 'ch'), ('edx', 'dx', 'dl', 'dh'),
                         ('ebx', 'bx', 'bl', 'bh')):
    FAM.update({r32: (r32, 32), r16: (r32, 16), lo: (r32, 8), hi: (r32, 9)})
for r32, r16 in (('esi', 'si'), ('edi', 'di'), ('ebp', 'bp')):
    FAM.update({r32: (r32, 32), r16: (r32, 16)})
NAME = {v: k for k, v in FAM.items()}
REG = re.compile(r'\b(e[a-d]x|[a-d][xlh]|e?si|e?di|e?bp)\b')
FRAME = re.compile(r'\[(ebp|esp) ([-+]) (0x[0-9a-f]+|\d+)\]')
COMM = {'add', 'imul', 'and', 'or', 'xor', 'test'}
GP = ('eax', 'ecx', 'edx', 'ebx', 'esi', 'edi', 'ebp')


def norm_ops(t):
    """sort the terms of every [a + b + K] and the operands of commutative register-register ops"""
    def mem(m):
        body = m.group(1)
        terms = [x.strip() for x in re.split(r'\s*\+\s*', body.replace(' - ', ' + -'))]
        return '[' + ' + '.join(sorted(terms)) + ']'
    t = re.sub(r'\[([^\]]+)\]', mem, t)
    m = re.match(r'(\w+) (\w+), (\w+)$', t)
    if m and m.group(1) in COMM and REG.fullmatch(m.group(2)) and REG.fullmatch(m.group(3)):
        a, b = sorted((m.group(2), m.group(3)))
        t = '%s %s, %s' % (m.group(1), a, b)
    return t


def rename(t, mp):
    def f(m):
        fam, w = FAM[m.group(1)]
        return NAME.get((mp.get(fam, fam), w), m.group(1))
    return REG.sub(f, t)


def slotless(t):
    return FRAME.sub(lambda m: '[%s SLOT]' % m.group(1), t)


def fams(xs):
    return sorted({FAM[r][0] for t in xs for r in REG.findall(t) if FAM[r][0] in GP and FAM[r][0] != 'ebp'} |
                  {FAM[r][0] for t in xs for r in REG.findall(t) if FAM[r][0] == 'ebp' and '[ebp' not in t})


def best_rename(I, O, fn=lambda t: t):
    """a register bijection mapping ours to the image's that makes the multisets equal, or None"""
    ci = collections.Counter(fn(t) for t in I)
    fs = sorted(set(fams(I)) | set(fams(O)))
    if len(fs) > 7:
        return None
    for perm in itertools.permutations(fs):
        mp = dict(zip(fs, perm))
        if all(k == v for k, v in mp.items()):
            continue
        if collections.Counter(fn(rename(t, mp)) for t in O) == ci:
            return {k: v for k, v in mp.items() if k != v}
    return None


def kind_of(t):
    m = re.match(r'(\w+)\s*(.*)$', t)
    op, rest = (m.group(1), m.group(2)) if m else (t, '')
    ops = [x.strip() for x in re.split(r',\s*(?![^\[]*\])', rest)] if rest else []
    if op == 'mov' and len(ops) == 2:
        d, s = ops
        if REG.fullmatch(d) and REG.fullmatch(s):
            return 'copy'
        if REG.fullmatch(d) and '[' in s:
            return 'reload' if FRAME.search(s) or '<r>' in s and '+' not in s.split('[')[1] else 'load'
        if '[' in d and REG.fullmatch(s):
            return 'spill' if FRAME.search(d) else 'store'
        if REG.fullmatch(d) and re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', s):
            return 'const'
        if '[' in d:
            return 'store-imm'
    if op == 'xor' and len(ops) == 2 and ops[0] == ops[1]:
        return 'const'
    if op == 'or' and len(ops) == 2 and ops[1] in ('0xffffffff', '-1'):
        return 'const'
    if op == 'push':
        return 'push-reg' if ops and REG.fullmatch(ops[0]) else 'push-imm' if ops and re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', ops[0]) else 'push'
    if op in ('add', 'sub') and ops and ops[0] == 'esp':
        return 'stack'
    return 'other'


def classify(I, O):
    """-> (class, detail dict) for one hunk (image texts I, ours texts O)"""
    if I == O:
        return 'jump', {}
    if collections.Counter(I) == collections.Counter(O):
        return 'order', {}
    nI, nO = [norm_ops(t) for t in I], [norm_ops(t) for t in O]
    if collections.Counter(nI) == collections.Counter(nO):
        return 'operands', {'order': nI != nO}
    mp = best_rename(I, O)
    if mp is None:
        mp2 = best_rename(nI, nO)
        if mp2 is not None:
            return 'regs', {'map': mp2, 'operands': True}
    else:
        return 'regs', {'map': mp, 'order': [rename(t, mp) for t in O] != I}
    sI, sO = [slotless(t) for t in nI], [slotless(t) for t in nO]
    if collections.Counter(sI) == collections.Counter(sO):
        return 'slots', {}
    mp = best_rename(sI, sO)
    if mp is not None:
        return 'slots', {'map': mp}
    # presence: what is left after the best renaming (none, or the one that leaves least)
    best = None
    fs = sorted(set(fams(sI)) | set(fams(sO)))
    perms = itertools.permutations(fs) if len(fs) <= 6 else [fs]
    for perm in perms:
        mp = {k: v for k, v in zip(fs, perm) if k != v}
        rO = [rename(t, mp) for t in sO]
        ci, co = collections.Counter(sI), collections.Counter(rO)
        left = sum(((ci - co) + (co - ci)).values())
        if best is None or left < best[0]:
            best = (left, mp, ci - co, co - ci)
    _, mp, oi, oo = best
    img = [t for t, k in zip(I, sI) if oi.get(k, 0) > 0 and not oi.subtract({k: 1})]
    ours = [t for t, k in zip(O, [rename(x, mp) for x in sO]) if oo.get(k, 0) > 0 and not oo.subtract({k: 1})]
    return 'presence', {'map': mp, 'img': [(t, kind_of(t)) for t in img], 'ours': [(t, kind_of(t)) for t in ours]}


# ---- symbolic evaluation of one region (a straight-line stretch around a hunk) ---------------------------------
IMM = re.compile(r'-?(0x[0-9a-f]+|\d+)$')
WID = {'byte': 8, 'word': 16, 'dword': 32, 'qword': 64}


def _int(x):
    return int(x, 16) if x.lstrip('-').startswith('0x') and not x.startswith('-') else (-int(x[1:], 16) if x.startswith('-0x') else int(x))


class Ev:
    """values are tuples: ('in', fam) live-in; ('k', n); ('m', width, addr) a load; (op, a, b...) an operation;
    ('sub', part, v) a register part read; ('ins', part, old, v) a part written"""

    def __init__(s):
        s.regs = {}
        s.effects = []      # stores, compares, calls, unknown: order-free multiset
        s.pushes = []       # argument order is an effect sequence
        s.written = set()
        s.produced = []     # every value written to a register, in order (intermediate values count too)
        s.mem = {}
        s.flags = None
        s.ncall = 0

    def rget(s, r):
        fam, w = FAM[r]
        v = s.regs.get(fam, ('in', fam))
        if w == 32:
            return v
        if v[0] == 'ins' and v[1] == w:
            return v[3]
        return ('sub', w, v)

    def rset(s, r, val):
        fam, w = FAM[r]
        s.written.add(fam)
        s.produced.append(val)
        if w == 32:
            s.regs[fam] = val
        else:
            s.regs[fam] = ('ins', w, s.regs.get(fam, ('in', fam)), val)

    def addr(s, t):
        m = re.search(r'\[([^\]]+)\]', t)
        sym = t[:m.start()].split()[-1] if t[:m.start()].split() and t[:m.start()].split()[-1] not in ('ptr',) else ''
        terms = []
        for x in re.split(r'\s*\+\s*', m.group(1).replace(' - ', ' + -')):
            x = x.strip()
            if '*' in x:
                a, k = x.split('*')
                terms.append(('*', s.rget(a.strip()), ('k', int(k))))
            elif REG.fullmatch(x):
                terms.append(s.rget(x))
            elif x == '<r>' or not IMM.match(x):
                terms.append(('sym', x))
            else:
                terms.append(('k', _int(x)))
        if sym:
            terms.append(('sym', sym))
        return ('+',) + tuple(terms)

    def val(s, o):
        if REG.fullmatch(o):
            return s.rget(o)
        if IMM.match(o):
            return ('k', _int(o))
        if '[' in o:
            w = WID.get(o.split()[0], 32)
            a = s.addr(o)
            # no store-to-load forwarding: relocated addresses are masked (<r>), so two globals look alike
            return ('m', w, a)
        return ('sym', o)

    def put(s, o, v):
        if REG.fullmatch(o):
            s.rset(o, v)
        elif '[' in o:
            w = WID.get(o.split()[0], 32)
            a = s.addr(o)
            s.mem[(w, a)] = v
            s.effects.append(('st', w, a, v))
        else:
            s.effects.append(('?put', o, v))

    def step(s, t):
        m = re.match(r'(\w+)\s*(.*)$', t)
        op, rest = m.group(1), m.group(2).strip()
        ops = [x.strip() for x in re.split(r',\s*(?![^\[]*\])', rest)] if rest else []
        if op in ('add', 'sub') and ops and ops[0] == 'esp':
            return
        if op == 'mov':
            s.put(ops[0], s.val(ops[1]))
        elif op in ('movsx', 'movzx'):
            s.put(ops[0], (op[3:], s.val(ops[1])))
        elif op == 'lea':
            s.put(ops[0], s.addr(ops[1]))
        elif op in ('add', 'sub', 'and', 'or', 'xor', 'imul', 'shl', 'sal', 'sar', 'shr', 'adc', 'sbb') and len(ops) == 2:
            if op == 'xor' and ops[0] == ops[1]:
                v = ('k', 0)
            elif op == 'or' and ops[1] in ('0xffffffff', '-1'):
                v = ('k', -1)
            else:
                sym = {'add': '+', 'sub': '-', 'imul': '*', 'and': '&', 'or': '|', 'xor': '^', 'sal': '<<', 'shl': '<<'}.get(op, op)
                v = (sym, s.val(ops[0]), s.val(ops[1]))
            s.put(ops[0], v)
            s.flags = v
        elif op == 'imul' and len(ops) == 3:
            s.put(ops[0], ('*', s.val(ops[1]), s.val(ops[2])))
        elif op in ('inc', 'dec'):
            v = ('+', s.val(ops[0]), ('k', 1 if op == 'inc' else -1))
            s.put(ops[0], v)
            s.flags = v
        elif op in ('neg', 'not'):
            s.put(ops[0], (op, s.val(ops[0])))
        elif op in ('cmp', 'test'):
            s.flags = (op, s.val(ops[0]), s.val(ops[1]))
            s.effects.append(s.flags)
        elif op.startswith('set'):
            s.put(ops[0], ('set', op[3:], s.flags))
        elif op == 'cdq':
            s.rset('edx', ('sgn', s.rget('eax')))
        elif op in ('idiv', 'div'):
            n, d = ('pair', s.rget('edx'), s.rget('eax')), s.val(ops[0])
            s.rset('eax', ('/', n, d))
            s.rset('edx', ('%', n, d))
        elif op == 'push':
            s.pushes.append(s.val(ops[0]))
        elif op == 'pop':
            s.rset(ops[0], ('pop', len(s.pushes)))
        elif op == 'call':
            s.ncall += 1
            s.effects.append(('call', ops[0] if ops else '', tuple(s.pushes)))
            s.pushes = []
            for r in ('eax', 'ecx', 'edx'):
                s.rset(r, ('ret', s.ncall, r))
        elif op.startswith('j') or op == 'ret':
            s.effects.append(('br', op, s.flags))
        else:
            vs = tuple(s.val(o) for o in ops)
            s.effects.append(('?', op) + vs)
            if ops and REG.fullmatch(ops[0]):
                s.rset(ops[0], ('?', op) + vs)


COMMUT = {'+', '*', '&', '|', '^', 'test'}


def canon(e, sort=True, flat=False):
    if not isinstance(e, tuple) or not e:   # () is a call's empty push list (calculate_dimensions 0x603800)
        return e
    if e and e[0] in ('k', 'in', 'sym'):
        return e
    a = [canon(x, sort, flat) for x in e[1:]]
    op = e[0]
    if flat and op in ('+', '*'):
        b = []
        for x in a:
            if isinstance(x, tuple) and x and x[0] == op:
                b.extend(x[1:])
            else:
                b.append(x)
        a = b
        if op == '+':
            k = sum(x[1] for x in a if isinstance(x, tuple) and x[0] == 'k')
            a = [x for x in a if not (isinstance(x, tuple) and x[0] == 'k')] + ([('k', k)] if k else [])
    if sort and op in COMMUT or op == '+' and sort:
        a = sorted(a, key=repr)
    return (op,) + tuple(a)


def liveins(texts):
    s = Ev()
    seen = set()
    class Spy(dict):
        def get(self, k, d=None):
            if k not in self:
                seen.add(k)
            return dict.get(self, k, d)
    s.regs = Spy()
    for t in texts:
        try:
            s.step(t)
        except Exception:
            pass
    return sorted(f for f in seen if f in GP)


def linear(e):
    """an integer-linear normal form of + - * << by constants (x+x == x*2 == x<<1; add r,-3 == sub r,3): the
    instruction-selection level"""
    def lin(e):
        if not isinstance(e, tuple) or not e:
            return {repr(e): 1}
        op = e[0]
        if op == 'k':
            return {'1': e[1]}
        if op == '+':
            out = collections.Counter()
            for x in e[1:]:
                for k, v in lin(x).items():
                    out[k] += v
            return out
        if op == '-' and len(e) == 3:
            out = collections.Counter(lin(e[1]))
            for k, v in lin(e[2]).items():
                out[k] -= v
            return out
        if op == 'neg':
            return {k: -v for k, v in lin(e[1]).items()}
        if op in ('*', '<<') and len(e) == 3:
            a, b = e[1], e[2]
            if op == '<<' and isinstance(b, tuple) and b[0] == 'k':
                b = ('k', 1 << b[1])
            if isinstance(b, tuple) and b[0] == 'k':
                return {k: v * b[1] for k, v in lin(a).items()}
            if isinstance(a, tuple) and a[0] == 'k':
                return {k: v * a[1] for k, v in lin(b).items()}
        return {repr(tuple([op] + [linear(x) for x in e[1:]])): 1}
    return tuple(sorted((k, v) for k, v in lin(e).items() if v))


def evaluate_region(texts, inmap=None):
    s = Ev()
    if inmap:
        s.regs = {f: ('in', g) for f, g in inmap.items()}
    for t in texts:
        try:
            s.step(t)
        except Exception:
            s.effects.append(('?', t))
    return s


def signature(s, sort=True, flat=False, slots=False, lin=False):
    def c(e):
        e = canon(e, sort, flat)
        if slots:
            e = _slotless(e)
        return _linall(e) if lin else e
    eff = collections.Counter(repr(c(x)) for x in s.effects)
    push = [repr(c(x)) for x in s.pushes]
    fin = {f: repr(c(s.regs[f])) for f in s.written if f in s.regs}
    signature.produced = collections.Counter(repr(c(x)) for x in s.produced)
    return eff, push, fin


def _linall(e):
    if not isinstance(e, tuple) or not e or e[0] in ('k', 'in', 'sym'):
        return e
    if e[0] in ('+', '-', '*', '<<', 'neg'):
        return ('lin', linear(e))
    return tuple([e[0]] + [_linall(x) for x in e[1:]])


def _slotless(e):
    if not isinstance(e, tuple):
        return e
    if e and e[0] == '+' and any(x == ('in', 'ebp') for x in e[1:]) and any(isinstance(x, tuple) and x[0] == 'k' for x in e[1:]):
        return ('+', ('in', 'ebp'), ('slot',)) + tuple(x for x in e[1:] if x != ('in', 'ebp') and not (isinstance(x, tuple) and x[0] == 'k'))
    return tuple(_slotless(x) for x in e)


BARRIER = re.compile(r'^(j\w+|ret|call)\b')


def hunks(rows, gap=4):
    """differing rows grouped into hunks; two runs separated by at most `gap` aligned rows with no jump, return or
    call between them are one hunk (the aligner splits a reordered block around the rows it can pair)"""
    out, cur, pend = [], None, []
    for i, (k, o, c) in enumerate(rows):
        if k == '!!':
            if cur is None:
                cur = dict(i=i, j=i, I=[], O=[], io=[], oo=[])
                out.append(cur)
            cur['j'] = i
            for po, pc in pend:
                cur['I'].append(po[1]); cur['io'].append(po[0]); cur['O'].append(pc[1]); cur['oo'].append(pc[0])
            pend = []
            if o:
                cur['I'].append(o[1]); cur['io'].append(o[0])
            if c:
                cur['O'].append(c[1]); cur['oo'].append(c[0])
        elif k == '  ' and cur is not None and len(pend) < gap and not BARRIER.match(o[1]):
            pend.append((o, c))
        else:
            cur, pend = None, []
            if k == '!>':
                out.append(dict(i=i, j=i, I=[o[1]], O=[c[1]], io=[o[0]], oo=[c[0]], jump=True))
    return out


def region(rows, h, span=12):
    """the straight-line stretch around a hunk on both sides: back to the last jump/return/call (exclusive), forward
    to the next one (inclusive when it is a conditional jump or return: its flags or result are effects)"""
    lo = h['i']
    for _ in range(span):
        k, o, c = rows[lo - 1] if lo > 0 else (None, None, None)
        if k is None or any(x and BARRIER.match(x[1]) for x in (o, c)):
            break
        lo -= 1
    hi = h['j']
    for _ in range(span):
        if hi + 1 >= len(rows):
            break
        k, o, c = rows[hi + 1]
        hi += 1
        if any(x and BARRIER.match(x[1]) for x in (o, c)):
            if any(x and x[1].startswith('call') for x in (o, c)):
                hi -= 1
            break
    I = [o[1] for k, o, c in rows[lo:hi + 1] if o]
    O = [c[1] for k, o, c in rows[lo:hi + 1] if c]
    return I, O


def classify_region(RI, RO, I, O):
    """the hunk read through what the region computes: (class, detail)"""
    if I == O:
        return 'jump', {}
    if collections.Counter(I) == collections.Counter(O):
        return 'order', {}
    a = evaluate_region(RI)
    li = liveins(RO)
    maps = [None]
    if 1 <= len(li) <= 5:
        # the region may start with the same values in other registers (an earlier hunk's renaming)
        pool = sorted(set(li) | set(liveins(RI)))
        maps += [dict(zip(li, p)) for p in itertools.permutations(pool, len(li)) if list(p) != li][:400]
    for mp_in in maps:
        r = _classify_eval(a, evaluate_region(RO, mp_in), RI, RO, I, O)
        if r is not None:
            if mp_in:
                r[1]['livein'] = {k: v for k, v in mp_in.items() if k != v}
            return r
    cls, d = classify(I, O)
    if cls == 'presence':
        ki = {k for t, k in d.get('img', [])}
        ko = {k for t, k in d.get('ours', [])}
        if ('const' in ko and ki & {'store-imm', 'push-imm'}) or ('const' in ki and ko & {'store-imm', 'push-imm'}):
            # a constant in a register on one side, immediates on the other (its web served on one side only)
            return 'const', d
    if cls in ('regs', 'operands', 'order') and len(I) == len(O):
        # the region's effects differ (its context does), but inside the hunk only names / operand order differ
        return cls, dict(d, hunk_only=True)
    return ('presence' if cls in ('presence', 'slots', 'regs', 'operands') else cls), d


def _classify_eval(a, b, RI, RO, I, O):
    """the lowest level at which the region's effects agree; then what the registers hold at its end"""
    fallback = None
    for lvl, kw in (('exact', dict(sort=False)), ('commutative', dict(sort=True)), ('associative', dict(sort=True, flat=True)),
                    ('selection', dict(sort=True, flat=True, lin=True)), ('slots', dict(sort=True, flat=True, slots=True, lin=True))):
        ea, pa, fa = signature(a, **kw)
        qa = signature.produced
        eb, pb, fb = signature(b, **kw)
        qb = signature.produced
        if not (ea == eb and pa == pb):
            continue
        ca, cb = collections.Counter(fa.values()), collections.Counter(fb.values())
        nd = sum(((ca - cb) + (cb - ca)).values())
        npd = sum(((qa - qb) + (qb - qa)).values())   # intermediate values too
        rn0 = best_rename(I, O) or {}
        ordered = len(I) > 1 and collections.Counter(rename(t, rn0) for t in O) == collections.Counter(I) and \
            [rename(t, rn0) for t in O] != I
        mp = {}
        if nd == 0 and fa != fb:
            inv = {v: k for k, v in fa.items()}
            mp = {k: inv[v] for k, v in fb.items() if inv.get(v) != k}
        det = dict(level=lvl, regs=mp, order=ordered)
        if lvl == 'slots':
            if fallback is not None and (nd or npd >= fallback[4]):
                break   # the effects agreed already without renaming frame offsets, and renaming them fixes nothing
            if nd:
                det['regs_too'] = True
            return 'slots', det
        if lvl in ('associative', 'selection') and (fallback is None or npd < fallback[4]):
            # the same computation once + and * chains are flattened (the evaluation order of a chain: which
            # operand it starts from), or once integer-linear values are compared (another instruction sequence
            # for the same value: lea x+x / add, x*4; add -K / sub K); register differences follow from it
            return 'operands', dict(det, **({'assoc': True} if lvl == 'associative' else {'selection': True}))
        if nd == 0 and lvl in ('exact', 'commutative'):
            if mp:
                return 'regs', det
            rn = best_rename(I, O) if lvl == 'exact' else None
            if rn:
                # the same values in the same registers at the end, held by other registers on the way: which
                # copy a piece's register is (coalescing / the piece's register choice)
                return 'regs', dict(det, regs=rn)
            return ('operands' if lvl != 'exact' else 'order'), det
        if fallback is None:
            fallback = (nd, det, fa, fb, npd)
    if fallback is None:
        return None
    nd, det, fa, fb, _ = fallback
    # the same effects, but one side leaves other values in registers: a copy, load or constant kept
    ca, cb = collections.Counter(fa.values()), collections.Counter(fb.values())
    extra_i, extra_o = ca - cb, cb - ca
    cls, d = classify(I, O)
    det.update(d, kept_img=sorted(extra_i), kept_ours=sorted(extra_o))
    kept = list(extra_i) + list(extra_o)
    if kept and all((ca if v in extra_i else cb)[v] >= 2 for v in kept):
        return 'copy', det
    if kept and all(v.startswith("('k'") for v in kept):
        return 'const', det
    if kept and all(v.startswith("('in'") for v in kept):
        return 'copy', det
    if kept and all(v.startswith("('m'") for v in kept):
        return 'reload', det
    return 'kept', det


def reload_index(log):
    """ours offset -> the reload decision that made the load emitted there (reloadmodel.py trace log)"""
    import reloadmodel as RM
    D = RM.load(log)
    idx = {}
    for L in D['loads']:
        if L.get('emitted') and L.get('off') is not None:
            d = L.get('dec')
            idx[L['off']] = dict(piece=RM.label(L), kind=L['kind'], epoch=L['epoch'],
                                 join=('B%d <- P%d %s, %s' % (d['B'], d['P'], 'critical' if d['crit'] else 'one successor',
                                                             d['act'] or ('end of P' if not d['crit'] else 'edge block'))) if d else None,
                                 group=[RM.label(x) + ('@%x' % x['off'] if x.get('emitted') else '') for x in d['loads']] if d else None)
    return idx


LOADRX = re.compile(r'mov (\w+), dword ptr \[ebp - (0x[0-9a-f]+)\]$')


def decision(e):
    """the reload decision a hunk's loads read as (BACKEND 90 R1/R2/R4), from our creators and the image's rows"""
    cr = e.get('creators') or []
    if not cr:
        return None
    il = [t for t in e['I'] if LOADRX.match(t)]
    ol = [c for c in cr if LOADRX.match(c.get('text') or '')]
    edge = [c for c in ol if c.get('join')]
    first = [c for c in ol if c.get('kind') == 'first-use']
    img_jmp = any(t.startswith('jmp') for t in e['I'])
    homes_i = collections.Counter(LOADRX.match(t).group(2) for t in il)
    if img_jmp and homes_i and max(homes_i.values()) >= 2:
        return ('R2/57.1: the image loads %s on two edges into the same join, in different orders, so the cross-jumper '
                'keeps both copies; ours has %s. The image\'s pieces are live into the join on both predecessors (edge '
                'loads, R2) with different creation orders (R1, ids reversed by a re-split: BACKEND 90.1)%s' % (
                    ', '.join('[ebp-%s]' % h for h in sorted(homes_i)), 
                    ', '.join('%s %s (%s)' % (c['text'], c['piece'], c['kind']) for c in ol) or 'no such loads',
                    '; ours makes %s first-use loads inside the block (R4: our range starts in the join)' % ', '.join(c['piece'] for c in first) if first else ''))
    if edge and len(il) == len(ol) and len({c['join'] for c in edge}) == 1 and e['cls'] in ('order', 'kept', 'regs', 'slots'):
        g = edge[0]
        oi = [LOADRX.match(t).group(1) for t in il]
        oo = [LOADRX.match(c['text']).group(1) for c in ol]
        if oi != oo or e['cls'] == 'order':
            return ('R1: one edge decision (%s, epoch %s) creates %s in ascending piece id; the image emits %s. Its ids at '
                    'that epoch are in the other order: a re-split generation of different parity (BACKEND 90.1), or a '
                    'scheduler reorder inside the edge block (BACKEND 90)' % (g['join'], g['epoch'], ', '.join(g.get('group') or []),
                                                                                ' ; '.join(il)))
    if first and img_jmp:
        return 'R4: ours loads %s at first use inside the block; the image loads before a jmp (an edge block): its piece is live into the join' % ', '.join(c['piece'] for c in first)
    return None


def run(unit, addr, src=None, reload_log=None):
    import fe
    path = os.path.abspath(src) if src else os.path.join(fe.R, unit)
    text = open(path, encoding='latin-1').read()
    c, err = fe.compile_unit(unit, path, fe.PFX)
    if c is None:
        raise SystemExit('shapeinv: compile failed: %s' % (err or '')[-300:])
    r = fe.evaluate(c, text, addr)
    if 'error' in r:
        raise SystemExit('shapeinv: %s' % r['error'])
    ridx = reload_index(reload_log) if reload_log else {}
    out = []
    for h in hunks(r['rows']):
        if h.get('jump'):
            out.append(dict(cls='jump', img_off=h['io'][0] + r['lo'], ours_off=h['oo'][0], I=h['I'], O=h['O'], d={}))
            continue
        RI, RO = region(r['rows'], h)
        cls, d = classify_region(RI, RO, h['I'], h['O'])
        e = dict(cls=cls, img_off=(h['io'][0] + r['lo']) if h['io'] else None, ours_off=h['oo'][0] if h['oo'] else None,
                 I=h['I'], O=h['O'], d=d, rows=sum(((collections.Counter(h['I']) - collections.Counter(h['O'])) +
                                                   (collections.Counter(h['O']) - collections.Counter(h['I']))).values()) // 2 or 1)
        if ridx:
            e['creators'] = [dict(off=o, text=t, **{k: v for k, v in ridx[o].items() if k != 'off'})
                             for o, t in zip(h['oo'], h['O']) if o in ridx]
        dc = decision(e)
        if dc:
            e['decision'] = dc
        out.append(e)
    return r, out


SOURCE = {'order': 'scheduler order inside a block (vc6sched window: statement / evaluation order)',
          'copy': 'the same computation; one side keeps a copy in another register (a piece the coalescer kept apart)',
          'reload': 'the same computation; one side loads a value into a register the other reads from memory',
          'const': 'the same computation; a constant materialised in a register on one side, an immediate on the other',
          'kept': 'the same computation; the registers left holding values differ (a piece kept live on one side)',
          'operands': 'operand order / instruction selection (BACKEND 79; G11)',
          'regs': 'register names only: the named pieces or temporaries (deltasearch --target / regasg, G4)',
          'slots': 'frame offsets only (slotpack)',
          'presence': 'a load, store, copy or constant on one side only (reload / spill / copy placement)',
          'jump': 'a jump whose target differs (layout rung; xjmodel)'}
ORDER = ('presence', 'reload', 'copy', 'const', 'kept', 'slots', 'regs', 'operands', 'order', 'jump')


def summarize(out):
    cnt = collections.Counter()
    for e in out:
        cnt[e['cls']] += e.get('rows', 1)
    first = next((e for e in out if e['cls'] != 'jump'), out[0] if out else None)
    return cnt, first


def fmt(e):
    s = '%-9s img %s ours %s' % (e['cls'], '%x' % e['img_off'] if e['img_off'] is not None else '-',
                                 '%x' % e['ours_off'] if e['ours_off'] is not None else '-')
    d = e['d']
    if d.get('level'):
        s += '  [%s%s]' % (d['level'], ', order' if d.get('order') else '')
    for key in ('map', 'regs'):
        if d.get(key):
            s += '  ours->img ' + ','.join('%s->%s' % kv for kv in sorted(d[key].items()))
    if e['cls'] in ('copy', 'reload', 'const', 'kept'):
        s += '  kept in a register: img %s, ours %s' % (', '.join(d.get('kept_img', [])) or '-', ', '.join(d.get('kept_ours', [])) or '-')
        s += '  img-only: %s; ours-only: %s' % ('; '.join('%s (%s)' % x for x in d.get('img', [])) or '-',
                                                '; '.join('%s (%s)' % x for x in d.get('ours', [])) or '-')
    if e['cls'] != 'presence':
        for c in e.get('creators', ()):
            s += '\n            ours %x %s: %s' % (c['off'], c['text'], ', '.join('%s %s' % kv for kv in sorted(c.items()) if kv[0] not in ('text', 'off')))
    if e['cls'] == 'presence':
        s += '  img-only: %s; ours-only: %s' % ('; '.join('%s (%s)' % x for x in d.get('img', [])) or '-',
                                                '; '.join('%s (%s)' % x for x in d.get('ours', [])) or '-')
        for c in e.get('creators', ()):
            s += '\n            ours %x %s: %s' % (c['off'], c['text'], ', '.join('%s %s' % kv for kv in sorted(c.items()) if kv[0] not in ('text', 'off')))
    if e.get('decision'):
        s += '\n            decision: ' + e['decision']
    s += '\n            img:  ' + ' ; '.join(e['I']) + '\n            ours: ' + ' ; '.join(e['O'])
    return s


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit')
    ap.add_argument('addr')
    ap.add_argument('--src')
    ap.add_argument('--reload', metavar='LOG', help='reloadmodel.py trace log of the same source')
    ap.add_argument('--json')
    a = ap.parse_args()
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    r, out = run(unit, int(a.addr, 16), a.src, a.reload)
    cnt, first = summarize(out)
    print('%s %s: fe rows %d; hunks %d; rows by reading: %s' % (r['sym'], a.addr, r['diff'], len(out),
          ', '.join('%s %d' % (k, cnt[k]) for k in ORDER if cnt[k])))
    if first:
        print('first: %s -> %s' % (first['cls'], SOURCE[first['cls']]))
    for e in out:
        print('  ' + fmt(e))
    if a.json:
        json.dump(dict(sym=r['sym'], diff=r['diff'], counts=dict(cnt), first=first, hunks=out), open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
