#!/usr/bin/env python3
"""armswap.py: behaviour-preserving if/else arm rotations, ranked by block count first (r75a, 2026-11-27).

  armswap.py --sites <unit> <addr>                list the rewrites of one function (no compile)
  armswap.py --fn <unit> <addr> [--steps N] [--show N] [--write]   greedy sweep of one function
  armswap.py --rungs RUNGS.json OUTDIR [--skip A,..] [--steps N]   every non-exact function whose block, jcc or jmp
                                                  count differs from the image (rungs.py), resumable OUTDIR/log.jsonl

alt_get_ocean_detail 0x00462190 (commit 79b916fb0d): with the `point == 0` case first VC6 jump-threaded the
following test through the known `x == 0` and copied the threaded target into the first arm (124 blocks against
the image's 125); as the trailing else the arm ends in a jmp into the shared block. Which arm comes first is a
block-layout lever, not a neutral spelling. Rewrites (every if / else-if chain of the function's body; arms are
copied verbatim, an unbraced arm that would dangle an else is braced):

  S<k>[n|i|z]  swap at link k: `.. else if (ck) Ak else REST` -> `.. else if (NEG(ck)) { REST } else Ak` (k = 1 on
               a two-arm if is the plain then/else swap). No test moves: ck is still evaluated at the same point.
  M<j>-><m>    move case j to position m of a chain (flat), only when cj and every case it passes are side-effect
               free tests of one subject expression that are mutually exclusive (see below).
  T<j>[n|i|z]  rotate case j to the trailing else: moved last, then the last link swapped
               (`.. else if (NEG(cj)) E else Aj`); with no final else, only when the cases are exhaustive (the last
               test is dropped: `.. else Aj`).
  R[n|i|z]     `if (c) return A; return B;` -> `if (NEG(c)) return B; return A;`
  NEG: n = `!(c)` (rules.neg: a double negation is dropped), i = the inverse comparison (`a < b` -> `a >= b`,
       `==` <-> `!=`; relational only when no operand is a float: names declared `float`/`double` anywhere in
       src/ or a literal with a point; NaN makes `!(a < b)` differ from `a >= b`), z = `!v` <-> `v != 0` / `v == 0`
       (a single primary), De Morgan with every part inverted for a top-level `&&`/`||` chain (d).

Exclusivity / exhaustiveness: each test is parsed (C precedence: ! ~ unary -, * / %, + -, << >>, relational,
equality, & ^ |, && ||) over integer literals, named constants resolved from `#define N K` / `N = K,` in the
headers and the unit, and exactly one subject (an identifier, member or subscript chain without a call); both
tests are evaluated on a sample (-300..300, every constant +-2, OR-ed constant pairs, powers of two, int limits).
Disjoint on the sample = exclusive. A test with a call, ++/--, an assignment or a second subject is never moved.

Key per variant: (EH depth distance, named-call distance, |frame - image frame|, unmatched blocks (both sides'
blocks outside the longest common subsequence (a true LCS) of (terminator kind, call count) per block in layout
order),
jcc/jmp/call/ret count distance, control-flow hunks, rows), ranked lexicographically with rows before hunks
(a hunk count is a weak signal: alt_get_ocean_detail's S2n has 2 hunks at 190 rows, the real fix 3 at 79), plus `dir`, the distance of the jcc
mnemonic multiset (je/jne/jl/..., the image's compare direction). A variant that raises `dir` is rejected unless
it fixes a rung above hunks/rows (EH, calls, frame, blocks, counts): alt_get_ocean_detail's own fix raises it
0 -> 2 (the image still lays the centre case first), so a structural win with a `dir` rise is kept but flagged
for a look at the site's jcc in fe.py --all.
Greedy: the best variant that beats the base is applied and the function re-swept, up to --steps rounds
(AS_MAX variants per round, default 400; AS_MINROWS a rows-only gain must exceed, default 0; a variant above
AS_ROWCAP (1.5) x base rows + 20 is never better: a block count matched by accident, air_power 584 -> 3012). Lanes
FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1. Screen only: read the site with fe.py --all, confirm with recover measure.
Arm rotation can open a block scope (`{ REST }`), which moves the unit's `$SG` counter: rebind-literals after
applying; mind the count-sensitive canaries (AGENTS.md)."""
import sys, os, re, json, glob, collections, difflib
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, fnsweep, sdeck, callees as CL, cmpflip as CF
from rules import mask, match, skipws, neg as rneg
from condsplit import stmt_end, word

R = fe.R
MAXV = int(os.environ.get('AS_MAX', '400'))
MINROWS = int(os.environ.get('AS_MINROWS', '0'))
ROWCAP = float(os.environ.get('AS_ROWCAP', '1.5'))
INV = {'<': '>=', '>=': '<', '>': '<=', '<=': '>', '==': '!=', '!=': '=='}
REL = {'<', '>', '<=', '>='}

# ---------------------------------------------------------------- unit facts: floats and named constants
_FACTS = {}


def facts():
    if 'f' in _FACTS: return _FACTS['f'], _FACTS['k']
    fl = set(); k = {}
    for p in [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.cpp', recursive=True)]:
        try: t = open(p, encoding='latin-1').read()
        except OSError: continue
        for m in re.finditer(r'\b(?:float|double)\b\s*\*?\s*([A-Za-z_]\w*)((?:\s*\[[^\]]*\])*\s*(?:,\s*\*?\s*[A-Za-z_]\w*(?:\s*\[[^\]]*\])*\s*)*)[;=,)]', t):
            fl.add(m.group(1))
            for n in re.findall(r'[A-Za-z_]\w*', m.group(2)): fl.add(n)
        for m in re.finditer(r'(?m)^\s*#define\s+([A-Za-z_]\w*)\s+\(?(-?(?:0x[0-9A-Fa-f]+|\d+))[uUlL]*\)?\s*(?://.*)?$', t):
            k.setdefault(m.group(1), int(m.group(2), 0))
        for m in re.finditer(r'\b([A-Z_][A-Z0-9_]*)\s*=\s*(-?(?:0x[0-9A-Fa-f]+|\d+))[uUlL]*\s*[,}\n]', t):
            k.setdefault(m.group(1), int(m.group(2), 0))
    _FACTS['f'] = fl; _FACTS['k'] = k
    return fl, k


# ---------------------------------------------------------------- tiny C predicate evaluator
class NoParse(Exception): pass


PREC = [('||',), ('&&',), ('|',), ('^',), ('&',), ('==', '!='), ('<', '<=', '>', '>='), ('<<', '>>'), ('+', '-'),
        ('*', '/', '%')]


def lex(c):
    return [s for _, _, s in CF.tokens(c, 0, len(c))]


def subj_end(tk, i):
    """end index of a subject chain starting at identifier tk[i]"""
    j = i + 1
    while j < len(tk):
        if tk[j] in ('.', '->', '::') and j + 1 < len(tk) and re.match(r'[A-Za-z_]\w*$', tk[j + 1]): j += 2
        elif tk[j] == '[':
            d = 0; k = j
            while k < len(tk):
                if tk[k] == '[': d += 1
                elif tk[k] == ']':
                    d -= 1
                    if d == 0: break
                elif tk[k] in ('(',) and k and re.match(r'[A-Za-z_]\w*$', tk[k - 1]): raise NoParse('call')
                elif tk[k] in ('++', '--', '=') or tk[k] in CF.ASSIGN: raise NoParse('effect')
                k += 1
            if k >= len(tk): raise NoParse('bracket')
            j = k + 1
        else: break
    return j


def parse_pred(c):
    """-> (fn(v) -> int, subject text, constants) or raise NoParse"""
    _, K = facts()
    tk = lex(c); pos = [0]; subj = []; consts = set()

    def peek(): return tk[pos[0]] if pos[0] < len(tk) else None

    def take():
        pos[0] += 1; return tk[pos[0] - 1]

    def unary():
        t = peek()
        if t is None: raise NoParse('eof')
        if t in ('!', '~', '-', '+'):
            take(); f = unary()
            return {'!': lambda v: int(not f(v)), '~': lambda v: ~f(v), '-': lambda v: -f(v), '+': f}[t]
        if t == '(':
            take()
            # a cast: `(int)x` -> x
            if peek() in ('int', 'unsigned', 'short', 'char', 'long', 'signed') or (peek() or '').endswith('_t'):
                while peek() not in (')', None): take()
                take(); return unary()
            f = binary(0)
            if take() != ')': raise NoParse(')')
            return f
        if re.match(r'\d', t):
            take(); v = int(re.sub(r'[uUlL]+$', '', t), 0) if not re.search(r'[.eE]', t) or t.lower().startswith('0x') else None
            if v is None: raise NoParse('float literal')
            consts.add(v); return lambda _v, v=v: v
        if t in ('true', 'TRUE'): take(); return lambda _v: 1
        if t in ('false', 'FALSE', 'NULL'): take(); return lambda _v: 0
        if re.match(r'[A-Za-z_]\w*$', t):
            i = pos[0]; j = subj_end(tk, i)
            if j < len(tk) and tk[j] == '(': raise NoParse('call')
            if j < len(tk) and tk[j] in ('++', '--'): raise NoParse('effect')
            text = ' '.join(tk[i:j])
            if j == i + 1 and t in K and t not in subj:
                pos[0] = j; consts.add(K[t]); return lambda _v, v=K[t]: v
            subj.append(text); pos[0] = j
            return lambda v: v
        raise NoParse('token ' + t)

    def binary(lvl):
        if lvl == len(PREC): return unary()
        f = binary(lvl + 1)
        while peek() in PREC[lvl]:
            op = take(); g = binary(lvl + 1)
            f = OPF[op](f, g)
        return f
    f = binary(0)
    if pos[0] != len(tk): raise NoParse('trailing ' + str(peek()))
    if len(set(subj)) != 1: raise NoParse('subjects %d' % len(set(subj)))
    return f, subj[0], consts


def _div(a, b):
    if b == 0: raise ZeroDivisionError
    q = abs(a) // abs(b); return q if (a >= 0) == (b >= 0) else -q


OPF = {
    '||': lambda f, g: lambda v: int(bool(f(v)) or bool(g(v))),
    '&&': lambda f, g: lambda v: int(bool(f(v)) and bool(g(v))),
    '|': lambda f, g: lambda v: f(v) | g(v), '^': lambda f, g: lambda v: f(v) ^ g(v),
    '&': lambda f, g: lambda v: f(v) & g(v),
    '==': lambda f, g: lambda v: int(f(v) == g(v)), '!=': lambda f, g: lambda v: int(f(v) != g(v)),
    '<': lambda f, g: lambda v: int(f(v) < g(v)), '<=': lambda f, g: lambda v: int(f(v) <= g(v)),
    '>': lambda f, g: lambda v: int(f(v) > g(v)), '>=': lambda f, g: lambda v: int(f(v) >= g(v)),
    '<<': lambda f, g: lambda v: f(v) << (g(v) & 31), '>>': lambda f, g: lambda v: f(v) >> (g(v) & 31),
    '+': lambda f, g: lambda v: f(v) + g(v), '-': lambda f, g: lambda v: f(v) - g(v),
    '*': lambda f, g: lambda v: f(v) * g(v), '/': lambda f, g: lambda v: _div(f(v), g(v)),
    '%': lambda f, g: lambda v: f(v) - _div(f(v), g(v)) * g(v),
}


def sample(consts):
    s = set(range(-300, 301)) | {2 ** 31 - 1, -2 ** 31, 0xFFFF, 0x7FFF, 0xFF}
    s |= {1 << k for k in range(31)} | {-(1 << k) for k in range(31)}
    cs = list(consts)
    for k in cs:
        s |= {k + d for d in range(-2, 3)}
    for a in cs:
        for b in cs: s.add(a | b)
    return s


def truth(fs, consts):
    out = []
    for v in sample(consts):
        try: out.append(tuple(bool(f(v)) for f in fs))
        except ZeroDivisionError: return None
    return out


def preds(conds):
    """parsed predicates of conds over one common subject, or None"""
    ps = []
    for c in conds:
        try: ps.append(parse_pred(c))
        except (NoParse, ValueError, RecursionError): return None
    if len({p[1] for p in ps}) != 1: return None
    return ps


def exclusive(c1, c2):
    ps = preds([c1, c2])
    if not ps: return False
    tv = truth([p[0] for p in ps], ps[0][2] | ps[1][2])
    return tv is not None and not any(a and b for a, b in tv)


def exhaustive(conds):
    ps = preds(conds)
    if not ps: return False
    cs = set().union(*(p[2] for p in ps))
    tv = truth([p[0] for p in ps], cs)
    return tv is not None and all(any(r) for r in tv)


# ---------------------------------------------------------------- negations
def top_split(c, ops):
    tk = CF.tokens(c, 0, len(c)); d = 0; cut = []
    for p, q, s in tk:
        if s in '([': d += 1
        elif s in ')])': d -= 1
        elif d == 0 and s in ops: cut.append((p, q, s))
    return tk, cut


def is_float(c):
    fl, _ = facts()
    if re.search(r'(?<![\w.])\d+\.\d*|\d+[eE][-+]?\d|\b\d+\.\b', c): return True
    return any(n in fl for n in re.findall(r'[A-Za-z_]\w*', c))


def inv_simple(c):
    """inverse comparison of one top-level comparison, or None"""
    c = c.strip()
    tk, cut = top_split(c, set(INV) | {'&&', '||', '?', '=', ',', '+=', '-=', '|=', '&=', '<<=', '>>='})
    if len(cut) != 1 or cut[0][2] not in INV: return None
    p, q, op = cut[0]
    if op in REL and is_float(c): return None
    return c[:p].rstrip() + ' ' + INV[op] + ' ' + c[q:].lstrip()


def primary(c):
    c = c.strip()
    tk = CF.tokens(c, 0, len(c))
    if not tk: return False
    try:
        if not re.match(r'[A-Za-z_]\w*$', tk[0][2]): return False
        toks = [s for _, _, s in tk]; j = subj_end(toks, 0)
        if j < len(toks) and toks[j] == '(':
            q = match(c, tk[j][0], '(', ')')
            return q == len(c) - 1
        return j == len(toks)
    except NoParse:
        return False


def negs(c):
    """[(tag, negated text)] distinct spellings of !(c)"""
    c = ' '.join(c.split())
    out = [('n', rneg(c))]
    i = inv_simple(c)
    if i: out.append(('i', i))
    if primary(c): out.append(('z', c + ' == 0'))
    elif c.startswith('!') and primary(c[1:]): out.append(('z', c[1:].strip() + ' != 0'))
    tk, cut = top_split(c, {'&&', '||', '?', '=', ','})
    ops = {s for _, _, s in cut}
    if cut and ops <= {'&&', '||'} and len(ops) == 1:
        parts = []; s0 = 0
        for p, q, _ in cut: parts.append(c[s0:p]); s0 = q
        parts.append(c[s0:])
        ip = []
        for x in parts:
            x = x.strip(); y = inv_simple(x)
            if y is None and primary(x): y = '!' + x
            elif y is None and x.startswith('!') and primary(x[1:]): y = x[1:].strip()
            if y is None: ip = None; break
            ip.append(y if not top_split(y, {'&&', '||'})[1] else '(' + y + ')')
        if ip: out.append(('d', (' || ' if '&&' in ops else ' && ').join(ip)))
    seen = set(); res = []
    for tag, x in out:
        if x not in seen: seen.add(x); res.append((tag, x))
    return res


# ---------------------------------------------------------------- chains
def chains(t, addr):
    """[(start, end, cases=[(cond, arm, braced)], E or None, line)] for each if-chain head in the function body"""
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = mask(t)
    b0 = mt.find('{', mt.find('\n', lo))
    if b0 < 0 or b0 > hi: return [], mt
    body = re.sub(r'(?m)^[ \t]*#.*$', lambda m: '#' * len(m.group(0)), mt[b0:hi])
    mt = mt[:b0] + body + mt[hi:]
    out = []
    for m in re.finditer(r'\bif\s*\(', mt[b0:hi]):
        i = b0 + m.start()
        if word(mt, i) != 'if': continue
        if re.search(r'\belse\s*$', mt[max(0, i - 16):i]): continue
        cases = []; E = None; k = i; ok = True; end = None
        while True:
            p = skipws(mt, k + 2)
            if mt[p] != '(': ok = False; break
            q = match(mt, p, '(', ')')
            if q < 0 or q >= hi: ok = False; break
            a0 = skipws(mt, q + 1); a1 = stmt_end(mt, a0, hi)
            if a1 is None: ok = False; break
            cases.append(((p + 1, q), (a0, a1)))
            e = skipws(mt, a1)
            if word(mt, e) == 'else':
                e0 = skipws(mt, e + 4)
                if word(mt, e0) == 'if': k = e0; continue
                e1 = stmt_end(mt, e0, hi)
                if e1 is None: ok = False; break
                E = (e0, e1); end = e1; break
            end = a1; break
        if not ok: continue
        if '#' in mt[i:end]: continue
        out.append((i, end, cases, E, t.count('\n', 0, i) + 1))
    return out, mt


def arm_text(t, mt, span, then_pos):
    """an arm's text; braced when it sits before an `else` and is an unbraced compound statement"""
    a, b = span; s = t[a:b]
    if then_pos and mt[a] != '{' and word(mt, a) in ('if', 'for', 'while', 'do', 'switch'): return '{ ' + s + ' }'
    return s


def render(cases, E):
    """cases = [(cond, arm)], E = arm or None -> chain text"""
    s = ''
    for j, (c, a) in enumerate(cases):
        s += ('if (' if j == 0 else ' else if (') + c + ') ' + a
    if E is not None: s += ' else ' + E
    return s


def pure(c):
    try:
        parse_pred(c); return True
    except (NoParse, ValueError, RecursionError):
        return False


def has_case(mt, a, b):
    seg = mt[a:b]
    return bool(re.search(r'\b(case|default)\b\s*[^:]*:', seg)) and 'switch' not in seg


def variants(t, addr):
    """[(start, end, replacement, label)]"""
    ch, mt = chains(t, addr)
    out = []
    for (i, end, cases, E, L) in ch:
        conds = [' '.join(t[a:b].split()) for (a, b), _ in cases]
        if any('//' in t[a:b] or '/*' in t[a:b] for (a, b), _ in cases): continue
        if any(has_case(mt, a, b) for _, (a, b) in cases) or (E and has_case(mt, *E)): continue
        n = len(cases)
        A_then = [arm_text(t, mt, sp, True) for _, sp in cases]
        A_last = [arm_text(t, mt, sp, False) for _, sp in cases]
        Et = arm_text(t, mt, E, False) if E else None
        Et_then = arm_text(t, mt, E, True) if E else None
        nl = t.count('\n', i, end)
        pad = lambda s: s + '\n' * max(0, nl - s.count('\n'))
        # S<k>: swap at link k
        for k in range(n):
            if k == n - 1 and E is None: continue
            if k < n - 1:
                rest = render([(conds[j], A_then[j] if j < n - 1 or E is not None else A_last[j]) for j in range(k + 1, n)], Et)
                rest = '{ ' + rest + ' }'
            else:
                rest = Et_then
            for tag, ng in negs(conds[k]):
                pre = [(conds[j], A_then[j]) for j in range(k)]
                txt = render(pre + [(ng, rest)], A_last[k])
                out.append((i, end, pad(txt), 'S%d%s@%d' % (k + 1, tag, L)))
        # M / T: case reorders under exclusivity
        if n >= 2 and all(pure(c) for c in conds):
            ex = {(x, y): exclusive(conds[x], conds[y]) for x in range(n) for y in range(n) if x < y}
            exc = lambda x, y: ex[(min(x, y), max(x, y))]
            for j in range(n):
                for m in range(n):
                    if m == j: continue
                    passed = range(m, j) if m < j else range(j + 1, m + 1)
                    if not all(exc(j, x) for x in passed): continue
                    order = [x for x in range(n) if x != j]; order.insert(m, j)
                    last = order[-1]
                    if m != n - 1:
                        cs = [(conds[x], A_then[x] if (x != last or E is not None) else A_last[x]) for x in order]
                        out.append((i, end, pad(render(cs, Et)), 'M%d->%d@%d' % (j + 1, m + 1, L)))
                    else:
                        cs = [(conds[x], A_then[x]) for x in order[:-1]]
                        if E is not None:
                            for tag, ng in negs(conds[j]):
                                out.append((i, end, pad(render(cs + [(ng, Et_then)], A_last[j])), 'T%d%s@%d' % (j + 1, tag, L)))
                            out.append((i, end, pad(render(cs + [(conds[j], A_then[j])], Et)), 'M%d->%d@%d' % (j + 1, m + 1, L)))
                        else:
                            out.append((i, end, pad(render(cs + [(conds[j], A_last[j])], None)), 'M%d->%d@%d' % (j + 1, m + 1, L)))
                            if exhaustive(conds):
                                out.append((i, end, pad(render(cs, A_last[j])), 'T%d@%d' % (j + 1, L)))
            # a trailing case of an exhaustive chain with no else: its test dropped (`.. else An`)
            if E is None and exhaustive(conds):
                cs = [(conds[x], A_then[x]) for x in range(n - 1)]
                out.append((i, end, pad(render(cs, A_last[n - 1])), 'T%d@%d' % (n, L)))
        # R: if (c) return A; return B;
        if n == 1 and E is None:
            a0, a1 = cases[0][1]
            inner = t[a0:a1]
            if mt[a0] == '{':
                im = mt[a0 + 1:a1 - 1].strip()
                if not re.match(r'return\b[^;{}]*;$', im): continue
                ra = t[a0 + 1:a1 - 1].strip()
            else:
                if word(mt, a0) != 'return': continue
                ra = inner.strip()
            nx = skipws(mt, end)
            if word(mt, nx) != 'return': continue
            ne = stmt_end(mt, nx, len(mt))
            if ne is None: continue
            rb = t[nx:ne]
            nl2 = t.count('\n', i, ne)
            for tag, ng in negs(conds[0]):
                txt = 'if (' + ng + ') ' + rb + ' ' + ra
                out.append((i, ne, txt + '\n' * max(0, nl2 - txt.count('\n')), 'R%s@%d' % (tag, L)))
    seen = collections.Counter(); res = []; texts = set()
    for s, e, rep, lab in out:
        if t[s:e] == rep or (s, e, rep) in texts: continue
        texts.add((s, e, rep))
        seen[lab] += 1
        res.append((s, e, rep, lab if seen[lab] == 1 else '%s.%d' % (lab, seen[lab])))
    return res


# ---------------------------------------------------------------- evaluation
def jccs(code, org):
    return [i.mnemonic for i in fe.md.disasm(code, org) if i.mnemonic[0] == 'j' and i.mnemonic != 'jmp']


def blocks(L):
    import rungs
    return [(b['kind'], b['calls']) for b in rungs.blockrows(L)]


def unmatched(bi, bo):
    """blocks of either side outside the longest common (terminator kind, call count) block subsequence"""
    return len(bi) + len(bo) - 2 * lcs(bi, bo)


def lcs(a, b):
    """true LCS length (difflib's recursive longest-match is unstable on repetitive block sequences: Buffer::line's
    octant arms read 107 or 183 matched blocks for one swapped two-statement arm)"""
    if len(a) * len(b) > 12_000_000:
        return sum(x.size for x in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks())
    ids = {}; a = [ids.setdefault(x, len(ids)) for x in a]; b = [ids.setdefault(x, len(ids)) for x in b]
    prev = [0] * (len(b) + 1)
    for x in a:
        cur = [0]
        for j, y in enumerate(b):
            cur.append(prev[j] + 1 if x == y else (prev[j + 1] if prev[j + 1] > cur[j] else cur[j]))
        prev = cur
    return prev[-1]


def evaluate(unit, addr, lo, hi, text, pfx):
    """(eh, named, frame, unmatched blocks, count, hunks, rows, dir) or None"""
    path = '%s/as%s.cpp' % (sdeck.SCR, pfx); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit('src/' + unit, path, str(pfx))
    if c is None: return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return None
    sym, _, _ = fe.ident(text, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    img = fe.imgbytes(lo, hi)
    jm = lambda code, base: [i.mnemonic for i in fe.md.disasm(code, base) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    b = jm(sec.data, 0); a = jm(img, lo)
    ca = collections.Counter(sdeck.toks(a)); cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    da = collections.Counter(jccs(img, lo)); db = collections.Counter(jccs(sec.data, 0))
    dird = sum(abs(da[k] - db[k]) for k in set(da) | set(db))
    LI = fe.imgdis(lo, hi)
    LO = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    blk = unmatched(blocks(LI), blocks(LO))
    d = CL.diff(c, text, addr); named = None
    if d: ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    return (sdeck.ehdist(lo, c, sym), named, abs(CF.frame(sec.data) - CF.frame(img)), blk, cnt, h, r['diff'], dird)


def better(a, b):
    if a is None: return False
    if b is None: return True
    if a[7] > b[7] and tuple(-1 if x is None else x for x in a[:5]) >= tuple(-1 if x is None else x for x in b[:5]):
        return False      # reverses an image compare direction for a hunks/rows-only gain
    if a[6] > b[6] * ROWCAP + 20: return False   # a count matched by accident (air_power 584 -> 3012 rows)
    if a[:5] == b[:5] and a[6] != b[6]: return a[6] < b[6] - MINROWS
    o = lambda k: tuple(-1 if x is None else x for x in k[:5]) + (k[6], k[5])   # rows before hunks
    return o(a) < o(b)


def sweep_fn(unit, addr, lanes, steps=3, show=0, log=None):
    a = int(addr, 16); path = R + '/' + unit
    t = open(path, encoding='latin-1').read()
    _, _, ilo, ihi = fnsweep.span(t, a)
    u = unit[4:]
    B = evaluate(u, a, ilo, ihi, t, lanes[0])
    rec = dict(fn=[unit, addr], base=B, steps=[], tried=0, sites=0)
    if B is None: return rec, t
    rec['sites'] = len(chains(t, a)[0])
    tried = 0
    for step in range(steps):
        vs = variants(t, a)[:MAXV]
        if step == 0: rec['n1'] = len(vs)
        if not vs: break
        res = [None] * len(vs)

        def lane(j):
            for k in range(j, len(vs), len(lanes)):
                s, e, rep, _ = vs[k]
                res[k] = evaluate(u, a, ilo, ihi, t[:s] + rep + t[e:], lanes[j])
        with ThreadPoolExecutor(len(lanes)) as ex: list(ex.map(lane, range(len(lanes))))
        tried += len(vs)
        if show:
            order = sorted(range(len(vs)), key=lambda k: (res[k] is None, tuple(-1 if x is None else x for x in res[k]) if res[k] else ()))
            print('step', step, 'base', B, 'variants', len(vs))
            for k in order[:show]: print('  ', res[k], vs[k][3])
        best = None
        for k, r in enumerate(res):
            if better(r, B) and (best is None or better(r, res[best])): best = k
        rec.setdefault('exact', []).extend(vs[k][3] for k, r in enumerate(res) if r and r[6] == 0)
        if best is None: break
        s, e, rep, lab = vs[best]
        rec['steps'].append(dict(label=lab, base=B, key=res[best],
                                 wins=sorted([(vs[k][3], res[k]) for k in range(len(vs)) if better(res[k], B)],
                                             key=lambda kv: tuple(-1 if x is None else x for x in kv[1]))[:8]))
        if show: print('STEP', step, lab, B, '->', res[best], flush=True)
        t = t[:s] + rep + t[e:]; B = res[best]
    rec['tried'] = tried; rec['final'] = B
    return rec, t


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    norm = lambda u: u if u.startswith(('game/', 'libs/')) else 'game/' + u
    steps = int(opt('--steps', '3'))
    if '--sites' in a:
        i = a.index('--sites'); unit, addr = norm(a[i + 1]), a[i + 2]
        t = open(R + '/' + unit, encoding='latin-1').read()
        ch, _ = chains(t, int(addr, 16))
        print('chains', len(ch))
        for s, e, rep, lab in variants(t, int(addr, 16)):
            print('%-14s %s' % (lab, ' '.join(rep.split())[:200]))
        return
    lanes = CF.lanes_env()
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = norm(a[i + 1]), a[i + 2]
        rec, text = sweep_fn(unit, addr, lanes, steps=steps, show=int(opt('--show', '10')))
        print(json.dumps({k: v for k, v in rec.items() if k != 'steps'}))
        if '--write' in a and rec['steps']: open(R + '/' + unit, 'w', encoding='latin-1').write(text)
        return
    skip = set(x.upper().replace('0X', '') for x in (opt('--skip', '') or '').split(',') if x)
    outd = a[a.index('--rungs') + 2]
    work = []
    for r in json.load(open(opt('--rungs'))):
        if r.get('exact', True) or 'layout' not in r or r.get('claimed'): continue
        L = r['layout']
        if L['blocks'][0] != L['blocks'][1] or L['jcc'][0] != L['jcc'][1] or L['jmp'][0] != L['jmp'][1]:
            work.append((r['diff'], r['unit'], '0x' + r['addr']))
    work.sort()
    os.makedirs(outd, exist_ok=True)
    logp = outd + '/log.jsonl'; done = set()
    if os.path.exists(logp):
        for l in open(logp): done.add(tuple(json.loads(l)['fn']))
    for _, unit, addr in work:
        if (unit, addr) in done or addr.upper().replace('0X', '') in skip: continue
        try:
            rec, text = sweep_fn(unit, addr, lanes, steps=steps)
        except Exception as e:
            import traceback; traceback.print_exc()
            rec, text = dict(fn=[unit, addr], error=repr(e)[:300]), None
        if rec.get('steps'):
            open('%s/%s.cpp' % (outd, addr), 'w', encoding='latin-1').write(text)
        print(unit, addr, 'sites', rec.get('sites'), 'variants', rec.get('n1'), 'tried', rec.get('tried'), rec.get('base'), '->',
              rec.get('final'), [s['label'] for s in rec.get('steps', [])], 'EXACT' if rec.get('exact') else '', flush=True)
        open(logp, 'a').write(json.dumps(rec) + '\n')


if __name__ == '__main__':
    main()
