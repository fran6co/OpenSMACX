#!/usr/bin/env python3
"""fnbeam.py <unit> <addr> [--rules r1,..] [--width W] [--depth D] [--max-evals N] [--write] [--exact-only] [--diff] [--list] [--json OUT]

Beam search over single-site rewrites of one function, ranked by the sdeck structural key (EH distance, named
call distance, jcc/jmp/call/ret count distance, control-flow hunks, rows; compared with fnsweep.better). Where
fnsweep is greedy (one best improving site per round, stops when flat), fnbeam keeps the W best children of every
depth even when they do not beat the base (neutral and worse steps), so a two- or three-site spelling whose first
site alone is flat or worse can still be reached:

  depth d: every rule site in the function's span of every beam state is applied alone (text duplicates dropped),
           compiled on lanes FE_PFX_BASE..+FE_JOBS-1 and keyed; candidates whose emitted function (section bytes
           plus relocation symbol names) equals the base or an earlier candidate are dropped; the W best by key
           form the next beam. Stops early when a candidate is fe-exact.

Rules: fnsweep's (rules.py RULES: ifswap, elifswap, stmtswap, ternary, earlyret, declswap, cmpswap, iftern,
declsplit, gotoelse, elsegoto, ...) plus the round 12-15 levers defined here (MATCHING_GUIDE 4.0m-4.0p):
  assigntest  `T *p = E; if (p ..)` -> function-scope `T *p;` + `if ((p = E) != 0)`; `p = E; if (p ..)` ->
              `if ((p = E) != 0)` and back; `if (E) { T p = E; ..}` -> `if ((p = E) != 0) { .. }` (4.0m box_sprite)
  localreuse  a fresh local (declaration or for-init) becomes a same-type local or parameter that is dead there:
              every occurrence of the old one precedes it and no enclosing loop or label carries it (4.0n)
  localsplit  `v = E;` that starts a new web of v (all later uses in its block, no loop carry) -> a new variable,
              block-local or function-scope (4.0m "slot weights follow variable identity")
  inlineidx   `const int v = expr;` over unmodified locals -> expr at each use, and a repeated subscript
              expression -> a `const int` local (4.0p "a local index variable lets VC6 strength-reduce")
  neqzero     drop a `(X) != 0` / `(X) == 0` value form in a condition, or add one around a top-level &&/|| (4.0p)
  perarm      `f(.., c ? a : b, ..)` <-> `c ? f(..a..) : f(..b..)` / if-else per-arm calls, pure other operands
              only (4.0o, 4.0p "a literal ?: argument with per-arm pushes and one call")
Every rule is syntactic and conservative: a site whose safety (aliasing, liveness, side effects) cannot be shown
from the text is skipped. Candidates touching `// ORIGINAL:` lines are refused.

--write writes the best candidate when it beats the base (with --exact-only, only an fe-exact one).
Screens only; confirm with `recover measure`. Run under `uv run python`."""
import sys, os, re, json, hashlib, collections, difflib, functools
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, rules as RL, sdeck, fnsweep
import callees as CL

match, skipws, mask = RL.match, RL.skipws, RL.mask
KW = {'return', 'goto', 'delete', 'else', 'case', 'typedef', 'static', 'new', 'throw', 'sizeof', 'struct', 'class',
      'if', 'for', 'while', 'do', 'switch', 'break', 'continue', 'default', 'extern', 'using', 'namespace'}
SCALAR = r'(?:(?:unsigned|signed|short|long|int|char|bool|BOOL|float|double|uint8_t|uint16_t|uint32_t|int8_t|int16_t|int32_t|size_t|DWORD|WORD|BYTE|UINT|LONG)\b(?:\s+(?:int|long|char|short)\b)*)'


# ---------------------------------------------------------------- function structure
class Fn:
    """syntactic view of one function body in masked text"""
    def __init__(self, t, mt, lo, hi):
        self.t, self.mt = t, mt
        b0 = mt.find('{', lo)
        if b0 < 0 or b0 >= hi: raise ValueError('no body')
        b1 = match(mt, b0, '{', '}')
        if b1 < 0 or b1 > hi: raise ValueError('unbalanced body')
        self.b0, self.b1 = b0, b1
        self.sig = mt[lo:b0]
        self.blocks = []
        st = []
        for i in range(b0, b1 + 1):
            c = mt[i]
            if c == '{': st.append(i)
            elif c == '}' and st: self.blocks.append((st.pop(), i))
        self.loops = []
        for m in re.finditer(r'\b(for|while)\s*\(', mt[b0:b1]):
            p0 = b0 + m.end() - 1; p1 = match(mt, p0, '(', ')')
            if p1 < 0: continue
            q = skipws(mt, p1 + 1)
            if mt[q] == ';': self.loops.append((b0 + m.start(), q + 1)); continue   # do-while tail or empty body
            e = RL._stmt_full_end(mt, q)
            if e > 0: self.loops.append((b0 + m.start(), e))
        for m in re.finditer(r'\bdo\s*\{', mt[b0:b1]):
            q = b0 + m.end() - 1; e = match(mt, q, '{', '}')
            if e > 0: self.loops.append((b0 + m.start(), e + 1))
        self.labels = [b0 + m.start(1) for m in re.finditer(r'\n[ \t]*([A-Za-z_]\w*)[ \t]*:(?!:)', mt[b0:b1])
                       if m.group(1) not in ('default', 'public', 'private', 'protected')]
        self.params = {}; self.cparams = set()
        p1 = self.sig.rfind(')')
        if p1 >= 0:
            d = 0; p0 = -1
            for k in range(p1, -1, -1):
                if self.sig[k] == ')': d += 1
                elif self.sig[k] == '(':
                    d -= 1
                    if d == 0: p0 = k; break
            if p0 >= 0:
                for a in self.sig[p0 + 1:p1].split(','):
                    m = re.fullmatch(r'\s*(?:const\s+)?([A-Za-z_][\w:]*(?:\s*\*+\s*|\s+))(\w+)\s*', a)
                    if m and m.group(1).strip() not in KW: self.params[m.group(2)] = norm_type(m.group(1))
                    if m and (re.match(r'\s*const\b', a) or 'const' in m.group(1)): self.cparams.add(m.group(2))

    def block_of(self, pos):
        best = None
        for o, c in self.blocks:
            if o < pos < c and (best is None or o > best[0]): best = (o, c)
        return best

    def loops_at(self, pos):
        return [l for l in self.loops if l[0] <= pos < l[1]]

    def decls(self):
        """simple single declarations `T name [= E];` at a statement start -> list of dicts (memoized)"""
        if getattr(self, '_decls', None) is not None: return self._decls
        out = self._decls = []
        rx = re.compile(r'\n([ \t]+)(const\s+)?((?:unsigned\s+|signed\s+)?[A-Za-z_]\w*(?:::\w+)*(?:\s*\*+\s*(?:const\s+)?|\s+))(\w+)(?:\s*=\s*([^;]*))?;')
        for m in rx.finditer(self.mt, self.b0, self.b1):
            ty = m.group(3).strip()
            if ty.split()[0] in KW or m.group(4) in KW: continue
            if m.group(5) is not None and depth0_comma(self.mt[m.start(5):m.end(5)]): continue
            out.append(dict(s=m.start() + 1, e=m.end(), ind=m.group(1), const=bool(m.group(2)) or 'const' in m.group(3), ty=norm_type(m.group(3)),
                            name=m.group(4), init=None if m.group(5) is None else self.t[m.start(5):m.end(5)],
                            init_s=m.start(5)))
        return out

    def decl_types(self):
        d = dict(self.params)
        for x in self.decls(): d.setdefault(x['name'], x['ty'])
        return d


def norm_type(ty):
    ty = re.sub(r'\bconst\b', '', ty)
    return re.sub(r'\s*\*\s*', '*', ' '.join(ty.split())).strip()


def type_text(nt):
    """declaration text of a normalized type (`Foo*` -> `Foo *`)"""
    b = nt.rstrip('*'); st = nt[len(b):]
    return b + (' ' + st if st else ' ')


def depth0_comma(s):
    d = 0
    for c in s:
        if c in '([{': d += 1
        elif c in ')]}': d -= 1
        elif c == ',' and d == 0: return True
    return False


def occ(mt, name, s, e):
    """positions of identifier `name` (not a member access, not qualified) in mt[s:e]"""
    return [s + m.start() for m in re.finditer(r'(?<![\w\.])(?<!->)(?<!::)\b' + re.escape(name) + r'\b(?!\s*::)', mt[s:e])]


MOD = r'\s*(?:=(?!=)|\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=|\+\+|--)'


def modified(mt, name, s, e):
    for p in occ(mt, name, s, e):
        if re.match(MOD, mt[p + len(name):]): return True
        pre = mt[max(0, p - 3):p]
        if re.search(r'(\+\+|--|&)\s*$', pre) and not re.search(r'&&\s*$', pre): return True
    return False


def addr_taken(mt, name, s, e):
    for p in occ(mt, name, s, e):
        pre = mt[max(0, p - 3):p]
        if re.search(r'&\s*$', pre) and not re.search(r'&&\s*$', pre): return True
    return False


def rename(t, mt, name, new, s, e):
    out = []; last = s
    for p in occ(mt, name, s, e):
        out.append(t[last:p]); out.append(new); last = p + len(name)
    out.append(t[last:e])
    return ''.join(out)


PURE_BAD = re.compile(r'[A-Za-z_\]\)]\s*\(|\+\+|--|(?<![=!<>])=(?!=)|\bnew\b|\bdelete\b')


def pure(s):
    """no calls, no assignments, no increments (casts like `(int)x` are allowed)"""
    s2 = re.sub(r'\((?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_]\w*\s*\**\)', ' ', s)   # casts
    s2 = re.sub(r'\bsizeof\s*\(', ' (', s2)
    return not PURE_BAD.search(s2)


def fn_of(t, mt, lo, hi):
    try: return Fn(t, mt, lo, hi)
    except ValueError: return None


_FN = {}


_BODY = {}


def _body_end(t, p):
    """end of the body that the marker at p introduces (armwo.locate), or -1"""
    k = (len(t), hash(t), p)
    if k not in _BODY:
        if len(_BODY) > 4096: _BODY.clear()
        m = re.match(r'// ORIGINAL: (0x[0-9A-Fa-f]{8})', t[p:p + 24])
        try:
            import armwo
            bs, be, _ = armwo.locate(t, m.group(1))
            _BODY[k] = (bs, be)
        except BaseException:
            _BODY[k] = (-1, -1)
    return _BODY[k]


def marker_span(t, pos):
    """(lo, hi) of the function holding pos: its marker .. the next marker, extended to the body's closing brace
    when the body holds other ORIGINAL markers (static objects, e.g. boom 0x00504AA0, as in fnsweep.span); a pos
    past such an inner marker belongs to the enclosing function"""
    lo = t.rfind('// ORIGINAL: ', 0, pos + 13)
    if lo < 0: return None
    q, near = lo, lo
    for _ in range(12):                    # the outermost earlier marker whose body encloses pos
        p = t.rfind('// ORIGINAL: ', 0, q)
        if p < 0: break
        bs, be = _body_end(t, p)
        if bs < near and be > pos: lo = p
        q = p
    nx = t.find('// ORIGINAL: ', lo + 13)
    hi = nx if nx >= 0 else len(t)
    bs, be = _body_end(t, lo)
    if bs < hi < be: hi = be
    return lo, hi


def fn_cached(t, mt, pos):
    """the Fn whose span (marker_span) holds pos"""
    k = (hashlib.md5(t.encode('latin-1')).hexdigest(), pos)
    sp = marker_span(t, pos)
    if sp is None: return None
    lo, hi = sp
    k = (k[0], lo)
    if k not in _FN:
        if len(_FN) > 64: _FN.clear()
        _FN[k] = fn_of(t, mt, lo, hi)
    return _FN[k]


def fn_end(t, pos):
    """end of the marker span holding pos (the rules scan one function, not the rest of the file)"""
    sp = marker_span(t, pos)
    if sp is not None and sp[1] > pos + 13: return sp[1]
    nx = t.find('// ORIGINAL: ', pos + 13)
    return nx if nx >= 0 else len(t)


def unique_name(mt, base):
    k = 1
    while re.search(r'\b%s_%d\b' % (base, k), mt): k += 1
    return '%s_%d' % (base, k)


def top_insert(F):
    """position right after the function's opening brace line and its indentation"""
    nl = F.t.find('\n', F.b0)
    ind = re.match(r'[ \t]*', F.t[nl + 1:]).group(0) or '    '
    return nl, ind


INT32 = {'int', 'unsigned', 'unsigned int', 'long', 'unsigned long', 'BOOL', 'DWORD', 'UINT', 'LONG', 'int32_t',
         'uint32_t', 'size_t'}


def simple_type(ty):
    """a scalar or pointer type (no constructor/destructor to lose when a variable is merged or split)"""
    return ty.endswith('*') and re.fullmatch(r'[\w:]+\*+', ty) is not None or re.fullmatch(SCALAR, ty) is not None


def blk_end(F, pos):
    b = F.block_of(pos)
    return b[1] if b else F.b1


def inited_in(d, l0, l1):
    """declaration d has an initializer and lies inside the loop [l0, l1)"""
    return d is not None and d['init'] is not None and l0 <= d['s'] < l1


def back_goto(F, upto):
    """a label before `upto` that a later goto could reach (a backward jump re-enters a rewritten live range)"""
    return any(L < upto for L in F.labels) and re.search(r'\bgoto\b', F.mt[F.b0:F.b1]) is not None


def single_stmt(mt, q):
    """the one statement at q: braced `{ X; }` or bare `X;` -> (x0, x1, end) with X = [x0, x1), or None"""
    q = skipws(mt, q)
    if mt[q:q + 1] == '{':
        e = match(mt, q, '{', '}')
        if e < 0: return None
        x0 = skipws(mt, q + 1); x1 = mt.find(';', x0)
        if x1 < 0 or mt[x1 + 1:e].strip() or '{' in mt[x0:x1] or '}' in mt[x0:x1]: return None
        return x0, x1, e + 1
    if re.match(r'(if|for|while|do|switch|return|goto|break|continue|else)\b', mt[q:]): return None
    x1 = mt.find(';', q)
    if x1 < 0 or '{' in mt[q:x1] or '}' in mt[q:x1]: return None
    return q, x1, x1 + 1


# ---------------------------------------------------------------- rules
COND_TEST = r'if\s*\(\s*(!\s*)?{v}\s*(?:(!=|==)\s*(?:0|NULL|nullptr)\s*)?\)'


def rule_assigntest(t, mt, pos):
    out = []
    # (1) `T *p = E;` directly followed by `if (p)` / `if (!p)` / `if (p != 0)`: p to function scope, test assigns
    for m in re.finditer(r'\n([ \t]+)(?:const\s+)?([A-Za-z_][\w:]*\s*\*+\s*(?:const\s+)?|' + SCALAR + r'\s+)(\w+) = ([^;\n]+);[ \t]*\n[ \t]*', mt[pos:fn_end(t, pos)]):
        s = pos + m.start() + 1; nm = m.group(3); ty = norm_type(m.group(2))
        if m.group(2).split()[0] in KW: continue
        ifm = re.compile(COND_TEST.format(v=re.escape(nm))).match(mt, pos + m.end())
        if not ifm: continue
        E = t[pos + m.start(4):pos + m.end(4)]
        if re.search(r'\b' + re.escape(nm) + r'\b', mt[pos + m.start(4):pos + m.end(4)]) or depth0_comma(E): continue
        F = fn_cached(t, mt, s)
        if F is None or not (F.b0 < s < F.b1): continue
        blk = F.block_of(s)
        if blk is None: continue
        o = occ(mt, nm, F.b0, F.b1)
        if any(p < s or p > blk[1] for p in o) or nm in F.params: continue
        if len([d for d in F.decls() if d['name'] == nm]) != 1: continue
        neg = bool(ifm.group(1)) ^ (ifm.group(2) == '==')
        nl, ind = top_insert(F)
        cond = '(%s = %s) %s 0' % (nm, E.strip(), '==' if neg else '!=')
        if s <= nl: continue
        new = t[nl:s] + m.group(1) + 'if (' + cond + ')'
        rep = '\n' + ind + type_text(ty) + nm + ';' + new
        out.append((nl, ifm.end(), rep, 'assigntest-decl', s))
    # (2) `p = E;` followed by `if (p ..)`  ->  `if ((p = E) != 0)` (not after an else/label-less ambiguity)
    for m in re.finditer(r'\n([ \t]+)([A-Za-z_]\w*) = ([^;\n=][^;\n]*);[ \t]*\n[ \t]*', mt[pos:fn_end(t, pos)]):
        nm = m.group(2)
        if nm in KW: continue
        ifm = re.compile(COND_TEST.format(v=re.escape(nm))).match(mt, pos + m.end())
        if not ifm: continue
        E = t[pos + m.start(3):pos + m.end(3)]
        if depth0_comma(E): continue
        prev = mt[:pos + m.start() + 1].rstrip()
        if prev.endswith(')') or re.search(r'\belse\s*$', prev): continue   # unbraced if/else body
        neg = bool(ifm.group(1)) ^ (ifm.group(2) == '==')
        s = pos + m.start(2)
        out.append((s, ifm.end(), 'if ((%s = %s) %s 0)' % (nm, E.strip(), '==' if neg else '!='), 'assigntest-stmt'))
    # (3) reverse: `if ((p = E) != 0)` at statement level -> `p = E; if (p != 0)`
    for m in re.finditer(r'\n([ \t]+)if \(\((\w+) = ([^;\n]+)\) (!=|==) 0\)', mt[pos:fn_end(t, pos)]):
        nm = m.group(2); E = t[pos + m.start(3):pos + m.end(3)]
        p0 = pos + m.start() + 1 + len(m.group(1)) + 3
        if match(mt, p0, '(', ')') != pos + m.end() - 1: continue
        prev = mt[:pos + m.start() + 1].rstrip()
        if prev.endswith(')') or re.search(r'\belse\s*$', prev): continue
        s = pos + m.start() + 1; ind = m.group(1)
        out.append((s, pos + m.end(), ind + nm + ' = ' + E.strip() + ';\n' + ind + 'if (' + nm + ' ' + m.group(4) + ' 0)',
                    'assigntest-split'))
    # (4) `if (E) {\n T v = E; ...}` with the same E: v to function scope, test assigns
    for m in re.finditer(r'\bif \(([^;{}\n]+)\) \{[ \t]*\n([ \t]+)(?:const\s+)?([A-Za-z_][\w:]*\s*\*+\s*(?:const\s+)?|' + SCALAR + r'\s+)(\w+) = ([^;\n]+);', mt[pos:fn_end(t, pos)]):
        c = mt[pos + m.start(1):pos + m.end(1)].strip(); E = mt[pos + m.start(5):pos + m.end(5)].strip()
        if c != E or not pure(E): continue
        p0 = pos + m.start() + 3
        if match(mt, p0, '(', ')') != pos + m.end(1): continue
        nm = m.group(4); ty = norm_type(m.group(3))
        if not ty.endswith('*') and ty not in INT32: continue   # the test reads v, not E: no narrowing
        F = fn_cached(t, mt, pos + m.start())
        if F is None or not (F.b0 < pos + m.start() < F.b1): continue
        if len([d for d in F.decls() if d['name'] == nm]) != 1 or nm in F.params: continue
        ob = mt.find('{', pos + m.end(1)); cb = match(mt, ob, '{', '}')
        if any(p < ob or p > cb for p in occ(mt, nm, F.b0, F.b1)): continue
        nl, ind = top_insert(F)
        s = pos + m.start()
        if s <= nl: continue
        body = t[nl:s] + 'if ((%s = %s) != 0) {' % (nm, t[pos + m.start(1):pos + m.end(1)].strip())
        rep = '\n' + ind + type_text(ty) + nm + ';' + body
        out.append((nl, pos + m.end(), rep, 'assigntest-arm', s))
    out.sort(key=lambda c: c[0])
    return out


def rule_localreuse(t, mt, pos):
    out = []
    F = fn_cached(t, mt, pos)
    if F is None: return out
    decls = F.decls()
    cands = []   # (a_name, type, decl start, decl end, scope end, is_for)
    for d in decls:
        if d['s'] < pos or d['const'] and d['init'] is None: continue
        blk = F.block_of(d['s'])
        if blk is None: continue
        cands.append((d['name'], d['ty'], d['s'], d['e'], blk[1], False, d))
    for m in re.finditer(r'\bfor\s*\(\s*((?:unsigned\s+)?[A-Za-z_]\w*\s*\**)\s*(\w+) = ', mt[F.b0:F.b1]):
        if m.group(1).strip() in KW: continue
        s = F.b0 + m.start(); p0 = mt.find('(', s); p1 = match(mt, p0, '(', ')')
        if p1 < 0: continue
        q = skipws(mt, p1 + 1); e = RL._stmt_full_end(mt, q)
        if e < 0: continue
        cands.append((m.group(2), norm_type(m.group(1)), s, e, e, True, dict(s=F.b0 + m.start(1), e=F.b0 + m.end(2))))
    vdecl = {d['name']: d for d in decls}
    for a, ty, ds, de, se, isfor, d in cands:
        if addr_taken(mt, a, ds, se): continue
        if sum(1 for x in decls if x['name'] == a) + (1 if isfor else 0) != 1: continue
        if any(p > se for p in occ(mt, a, ds, blk_end(F, ds))): continue   # VC6 for-scope: used after the loop
        if not simple_type(ty): continue
        nb = 0
        pool = sorted(list(F.params.items()) + [(x['name'], x['ty']) for x in decls],
                      key=lambda bt: -max(occ(mt, bt[0], F.b0, F.b1) or [0]))
        for b, tb in pool:
            if b == a or tb != ty: continue
            ob = occ(mt, b, F.b0, F.b1)
            bd = vdecl.get(b)
            if bd is not None and bd['const'] or b in F.cparams: continue   # a const variable cannot take a's stores
            if (bd is not None and not ob) or any(p >= ds for p in ob): continue   # an unused parameter is dead
            if bd is not None:
                if sum(1 for x in decls if x['name'] == b) != 1: continue
                bblk = F.block_of(bd['s'])
                if bblk is None or not (bblk[0] < ds and se <= bblk[1]): continue   # b visible over a's scope
                if addr_taken(mt, b, F.b0, F.b1): continue
                first = ob[0]
            else:
                if addr_taken(mt, b, F.b0, F.b1): continue
                first = F.b0
            # loop carry: a loop around a's declaration that also holds an occurrence of b (unless b is
            # declared with an initializer inside that loop, so every iteration writes it first)
            if any(any(l0 <= p < l1 for p in ob) and not inited_in(bd, l0, l1) for l0, l1 in F.loops_at(ds)): continue
            if any(first <= L <= se for L in F.labels) or back_goto(F, se): continue
            # rewrite
            if isfor:
                rep = t[ds:d['s']] + rename(t, mt, a, b, d['e'] - len(a), se)
                out.append((ds, se, rep, 'localreuse:%s->%s' % (a, b), ds))
            else:
                init = d['init']; body = rename(t, mt, a, b, de, se)
                if init is None: out.append((ds, se, body.lstrip('\n'), 'localreuse:%s->%s' % (a, b), ds))
                else: out.append((ds, se, d['ind'] + b + ' = ' + init.strip() + ';' + body, 'localreuse:%s->%s' % (a, b), ds))
            nb += 1
            if nb >= 3: break   # the three most recently used dead candidates
    out.sort(key=lambda c: c[0])
    return out


def rule_localsplit(t, mt, pos):
    out = []
    F = fn_cached(t, mt, pos)
    if F is None: return out
    types = F.decl_types(); decls = F.decls()
    for m in re.finditer(r'\n([ \t]+)([A-Za-z_]\w*) = ([^;\n]+);', mt[F.b0:F.b1]):
        v = m.group(2); s = F.b0 + m.start() + 1
        if s < pos or v not in types or v in KW: continue
        ty = types[v]
        if not simple_type(ty): continue
        if re.search(r'\b' + re.escape(v) + r'\b', m.group(3)): continue
        prev = mt[:s].rstrip()
        if prev.endswith(')') or re.search(r'\belse\s*$', prev) or prev.endswith(':'): continue
        blk = F.block_of(s)
        if blk is None: continue
        ov = occ(mt, v, F.b0, F.b1)
        before = [p for p in ov if p < s]; after = [p for p in ov if p >= s]
        if not before or any(p > blk[1] for p in after): continue
        if sum(1 for x in decls if x['name'] == v) > 1 or addr_taken(mt, v, F.b0, F.b1): continue
        if v in F.cparams or any(x['name'] == v and x['const'] for x in decls): continue
        vd = next((x for x in decls if x['name'] == v), None)
        if any(any(l0 <= p < l1 for p in before) and not inited_in(vd, l0, l1) for l0, l1 in F.loops_at(s)): continue
        if any(s <= L <= blk[1] for L in F.labels) or back_goto(F, blk[1]): continue
        nn = unique_name(mt, v)
        body = rename(t, mt, v, nn, s, blk[1])
        ind = m.group(1)
        out.append((s, blk[1], ind + type_text(ty) + body[len(ind):], 'localsplit-block:%s' % v, s))
        nl, tind = top_insert(F)
        if nl < s:
            out.append((nl, blk[1], '\n' + tind + type_text(ty) + nn + ';' + t[nl:s] + body, 'localsplit-top:%s' % v, s))
    out.sort(key=lambda c: c[0])
    return out


IDXEXPR = re.compile(r'[\w\s\+\-\*/%<>&\|\^\(\)]+')


def int_operands(E, types):
    """identifiers of E, when every one is an int local/parameter or an ALL_CAPS constant; else None"""
    ids = set(re.findall(r'[A-Za-z_]\w*', E))
    for i in ids:
        if i in types:
            if types[i] != 'int': return None
        elif not re.fullmatch(r'[A-Z_][A-Z0-9_]*', i): return None
    return ids


def rule_inlineidx(t, mt, pos):
    out = []
    F = fn_cached(t, mt, pos)
    if F is None: return out
    types = F.decl_types(); decls = F.decls()
    # (a) `[const] int v = expr;` (v never written again) -> expr at each use
    for d in decls:
        if d['s'] < pos or d['init'] is None or d['ty'] != 'int': continue
        v = d['name']; E = mask(d['init']).strip()
        if not IDXEXPR.fullmatch(E) or not pure(E): continue
        ids = int_operands(E, types)
        if not ids: continue
        blk = F.block_of(d['s'])
        if blk is None or sum(1 for x in decls if x['name'] == v) != 1: continue
        if modified(mt, v, d['e'], blk[1]) or addr_taken(mt, v, d['e'], blk[1]): continue
        if any(modified(mt, i, d['e'], blk[1]) or addr_taken(mt, i, F.b0, F.b1) for i in ids if i in types): continue
        if any(p < d['s'] or p > blk[1] for p in occ(mt, v, F.b0, F.b1)): continue
        rep_e = d['init'].strip()
        if not re.fullmatch(r'\w+', rep_e): rep_e = '(' + rep_e + ')'
        ls = t.rfind('\n', 0, d['s'])
        out.append((ls, blk[1], rename(t, mt, v, rep_e, d['e'], blk[1]), 'inlineidx-inline:%s' % v, d['s']))
    # (b) a repeated non-trivial subscript expression -> `const int idx_N = expr;` before its first statement
    seen = set()
    for m in re.finditer(r'\[([^\[\]]+)\]', mt[F.b0:F.b1]):
        E = m.group(1).strip()
        if E in seen or not re.search(r'[\+\-\*/%<>&\|]', E) or not IDXEXPR.fullmatch(E) or not pure(E): continue
        seen.add(E)
        ids = int_operands(E, types)
        if not ids: continue
        uses = [F.b0 + u.start() for u in re.finditer(r'\[\s*' + re.escape(E) + r'\s*\]', mt[F.b0:F.b1])]
        if len(uses) < 2 or uses[0] < pos: continue
        blks = [b for b in F.blocks if b[0] < uses[0] and uses[-1] < b[1]]
        if not blks: continue
        blk = max(blks, key=lambda b: b[0])
        # last line start before the first use that begins a statement at the block's own depth
        ls = None
        for nl in [i for i in range(blk[0], uses[0]) if mt[i] == '\n']:
            seg = mt[blk[0] + 1:nl]
            prev = mt[:nl].rstrip()
            line = mt[nl + 1:mt.find('\n', nl + 1)]
            if seg.count('{') == seg.count('}') and prev[-1:] in (';', '{', '}') and line.strip() and \
                    not re.match(r'\s*(else\b|case\b|default\b|\}|\w+\s*:(?!:)|#)', line):
                ls = nl
        if ls is None: continue
        if any(modified(mt, i, ls, uses[-1]) or addr_taken(mt, i, F.b0, F.b1) for i in ids if i in types): continue
        nn = unique_name(mt, 'idx')
        ind = re.match(r'[ \t]*', t[ls + 1:]).group(0)
        parts = []; last = ls
        for u in uses:
            q = match(mt, u, '[', ']')
            parts.append(t[last:u]); parts.append('[' + nn + ']'); last = q + 1
        out.append((ls, last, '\n' + ind + 'const int ' + nn + ' = ' + t[F.b0 + m.start(1):F.b0 + m.end(1)].strip() + ';' + ''.join(parts),
                    'inlineidx-name', ls))
    out.sort(key=lambda c: c[0])
    return out


def rule_neqzero(t, mt, pos):
    out = []
    # drop: a parenthesised operand compared with 0 as a whole condition or as an &&/|| operand
    for m in re.finditer(r'(?:(?<=\bif \()|(?<=\bwhile \()|(?<=&& )|(?<=\|\| ))\(', mt[pos:fn_end(t, pos)]):
        p0 = pos + m.start(); p1 = match(mt, p0, '(', ')')
        if p1 < 0: continue
        z = re.compile(r' (!=|==) 0(?=\)| &&| \|\|)').match(mt, p1 + 1)
        if not z: continue
        inner = t[p0:p1 + 1]
        out.append((p0, z.end(), inner if z.group(1) == '!=' else '!' + inner, 'neqzero-drop'))
    # add: an if/while whose condition has a top-level && or ||
    for m in re.finditer(r'\b(if|while) \(', mt[pos:fn_end(t, pos)]):
        p0 = pos + m.end() - 1; p1 = match(mt, p0, '(', ')')
        if p1 < 0: continue
        c = mt[p0 + 1:p1]
        d = 0; top = False
        for k, ch in enumerate(c):
            if ch in '([': d += 1
            elif ch in ')]': d -= 1
            elif d == 0 and c[k:k + 2] in ('&&', '||'): top = True; break
        if not top or re.search(r'(!=|==) 0\s*$', c): continue
        out.append((p0 + 1, p1, '(' + t[p0 + 1:p1].strip() + ') != 0', 'neqzero-add'))
    out.sort(key=lambda c: c[0])
    return out


def split_args(mt, t, a0, a1):
    args = []; d = 0; last = a0
    for k in range(a0, a1):
        c = mt[k]
        if c in '([{': d += 1
        elif c in ')]}': d -= 1
        elif c == ',' and d == 0: args.append((last, k)); last = k + 1
    if t[last:a1].strip(): args.append((last, a1))
    return args


def top_ternary(s):
    """split `c ? a : b` at top level -> (c, a, b) or None"""
    d = 0; q = -1
    for k, ch in enumerate(s):
        if ch in '([{': d += 1
        elif ch in ')]}': d -= 1
        elif ch == '?' and d == 0 and q < 0: q = k
        elif ch == ':' and d == 0 and q >= 0 and s[k - 1:k + 1] != '::' and s[k:k + 2] != '::':
            return s[:q], s[q + 1:k], s[k + 1:]
    return None


CALLEE = r'[A-Za-z_][\w:]*(?:(?:\.|->)[A-Za-z_]\w*)*'
LHS = r'[A-Za-z_][\w\.\[\]]*(?:->[\w\.\[\]]+)*'


def stmt_start_ok(mt, s):
    prev = mt[:s].rstrip()
    return not (prev.endswith(')') or re.search(r'\b(else|do)\s*$', prev))


def rule_perarm(t, mt, pos):
    out = []
    # `[x = ]f(.., c ? a : b, ..);`  ->  per-arm if/else or ?: of two calls (all other operands pure)
    rx = re.compile(r'\n([ \t]+)((?:' + LHS + r' = )?)(' + CALLEE + r')\(')
    for m in rx.finditer(mt, pos, fn_end(t, pos)):
        s = m.start() + 1; a0 = m.end(); a1 = match(mt, a0 - 1, '(', ')')
        if a1 < 0 or mt[a1 + 1:a1 + 2] != ';' or m.group(3) in KW or not stmt_start_ok(mt, s): continue
        if not pure(m.group(2)[:-3] + ' ' + m.group(3)): continue
        args = split_args(mt, t, a0, a1)
        for i, (x0, x1) in enumerate(args):
            tri = top_ternary(mt[x0:x1])
            if not tri or not all(pure(x) for x in tri): continue
            if not all(pure(mt[y0:y1]) for j, (y0, y1) in enumerate(args) if j != i): continue
            off = x0 + len(tri[0]) + 1
            c = t[x0:x0 + len(tri[0])].strip()
            a = t[off:off + len(tri[1])].strip(); b = t[off + len(tri[1]) + 1:x1].strip()
            lead = re.match(r'\s*', t[x0:x1]).group(0)
            call = lambda v: t[m.start(3):x0] + lead + v + t[x1:a1 + 1]
            ind = m.group(1); lhs = t[m.start(2):m.end(2)]
            out.append((s, a1 + 2, ind + 'if (' + c + ') ' + lhs + call(a) + ';\n' + ind + 'else ' + lhs + call(b) + ';', 'perarm-if'))
            out.append((s, a1 + 2, ind + lhs + '(' + c + ') ? ' + call(a) + ' : ' + call(b) + ';', 'perarm-tern'))
    # reverse: `if (c) f(A); else f(B);` (arms optionally braced) with one differing argument -> f(.., c ? A : B, ..)
    for m in re.finditer(r'\n([ \t]+)if \(', mt[pos:fn_end(t, pos)]):
        s = pos + m.start() + 1; p0 = pos + m.end() - 1; p1 = match(mt, p0, '(', ')')
        if p1 < 0 or not stmt_start_ok(mt, s) or not pure(mt[p0 + 1:p1]): continue
        A = single_stmt(mt, p1 + 1)
        if not A: continue
        e = skipws(mt, A[2])
        if mt[e:e + 4] != 'else' or (mt[e + 4:e + 5].isalnum() or mt[e + 4:e + 5] == '_'): continue
        B = single_stmt(mt, e + 4)
        if not B: continue
        nx = skipws(mt, B[2])
        if mt[nx:nx + 4] == 'else': continue
        r = _merge_calls(t[A[0]:A[1]].strip(), t[B[0]:B[1]].strip(), t[p0 + 1:p1].strip())
        if r: out.append((s, B[2], m.group(1) + r + ';', 'perarm-merge'))
    # reverse: `c ? f(A) : f(B);` statement
    for m in re.finditer(r'\n([ \t]+)((?:' + LHS + r' = )?)\(?([^;?\n]+?)\)? \? (' + CALLEE + r'\([^;]*?\)) : (' + CALLEE + r'\([^;]*\));', mt[pos:fn_end(t, pos)]):
        s = pos + m.start() + 1
        if not stmt_start_ok(mt, s) or not pure(m.group(3)): continue
        g = lambda k: t[pos + m.start(k):pos + m.end(k)]
        r = _merge_calls(g(4), g(5), g(3).strip())
        if r: out.append((s, pos + m.end(), m.group(1) + g(2) + r + ';', 'perarm-merge-tern'))
    out.sort(key=lambda c: c[0])
    return out


def _merge_calls(A, B, cond):
    """two calls of one callee differing in exactly one argument -> the call with `(cond) ? a : b` there"""
    rx = r'((?:' + LHS + r' = )?' + CALLEE + r')\((.*)\)'
    ma = re.fullmatch(rx, A, re.S); mb = re.fullmatch(rx, B, re.S)
    if not ma or not mb or ma.group(1) != mb.group(1): return None
    xa = ma.group(2); xb = mb.group(2); mxa = mask(xa); mxb = mask(xb)
    if mxa.count('(') != mxa.count(')') or mxb.count('(') != mxb.count(')'): return None
    if match('(' + mxa + ')', 0, '(', ')') != len(mxa) + 1 or match('(' + mxb + ')', 0, '(', ')') != len(mxb) + 1: return None
    sa = split_args(mxa, xa, 0, len(xa)); sb = split_args(mxb, xb, 0, len(xb))
    if len(sa) != len(sb) or not sa: return None
    da = [xa[a:b].strip() for a, b in sa]; db = [xb[a:b].strip() for a, b in sb]
    diff = [i for i in range(len(da)) if da[i] != db[i]]
    if len(diff) != 1 or not all(pure(mask(x)) for x in da + [db[diff[0]]]): return None
    i = diff[0]; args = list(da)
    args[i] = '(%s) ? %s : %s' % (cond, da[i], db[i])
    return ma.group(1) + '(' + ', '.join(args) + ')'


NEW = {'assigntest': rule_assigntest, 'localreuse': rule_localreuse, 'localsplit': rule_localsplit,
       'inlineidx': rule_inlineidx, 'neqzero': rule_neqzero, 'perarm': rule_perarm}
for _k, _v in NEW.items(): RL.RULES.setdefault(_k, _v)
DEFAULT = fnsweep.DEFAULT + ',iftern,gotoelse,elsegoto,' + ','.join(NEW)

# ---------------------------------------------------------------- evaluation
SCR = fe.SCR + '/fnbeam'
os.makedirs(SCR, exist_ok=True)
ORIG = re.compile(r'// ORIGINAL:[^\n]*')


def evaluate(unit, addr, lo, hi, text, pfx):
    """-> (key, exact, code hash) or None"""
    path = '%s/v%s.cpp' % (SCR, pfx); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit('src/' + unit, path, str(pfx))
    if c is None: return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return None
    sym, _, _ = fe.ident(text, addr)
    try: s = c.function(sym)
    except Exception: return None
    sec = c.sections[s.section - 1]
    h = hashlib.md5(bytes(sec.data))
    for off, si, ty in sorted(sec.relocations):
        sy = c.symbols.get(si); h.update(('%d:%s:%d;' % (off, sy.name if sy else si, ty)).encode())
    b = [i.mnemonic for i in fe.md.disasm(sec.data, 0) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    a = [i.mnemonic for i in fe.md.disasm(fe.imgbytes(lo, hi), lo) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    ca = collections.Counter(sdeck.toks(a)); cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    hunks = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    d = CL.diff(c, text, addr); named = None
    if d:
        ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    return (sdeck.ehdist(lo, c, sym), named, cnt, hunks, r['diff']), r['exact'], h.hexdigest()


def cmp(x, y):
    a, b = x[0], y[0]
    if a is not None and b is not None and a[1] is None: a = a[:1] + (999,) + a[2:]
    return -1 if fnsweep.better(a, b) else 1 if fnsweep.better(b, a) else 0


def gen(t, addr, names):
    lo, hi, _, _ = fnsweep.span(t, addr); mt = mask(t); out = []
    for r in names:
        try:
            cs = list(RL.RULES[r](t, mt, lo))
        except Exception as e:
            print('RULE-ERROR', r, type(e).__name__, e, flush=True); continue
        for c in cs:
            s, e, rep, label = c[:4]
            if not (lo <= s and e <= hi): continue
            if ORIG.findall(t[s:e]) != ORIG.findall(rep) or ('BYTE_EXACT' in t[s:e]) != ('BYTE_EXACT' in rep): continue
            out.append((t[:s] + rep + t[e:], '%s@L%d' % (label, t.count('\n', 0, c[4] if len(c) > 4 else s) + 1)))
    return out


def beam(unit, addr, t, names, width, depth, max_evals, base, jobs, verbose=True):
    _, _, ilo, ihi = fnsweep.span(t, addr)
    B = evaluate(unit, addr, ilo, ihi, t, base)
    if B is None: print('BASE does not compile'); return None
    print('BASE', B[0], 'exact' if B[1] else '', flush=True)
    seen_src = {hashlib.md5(t.encode('latin-1')).digest()}; seen_code = {B[2]}
    states = [(B[0], t, [])]; best = (B[0], t, [], B[1]); exact = None
    for d in range(1, depth + 1):
        cand = []
        per = [gen(st[1], addr, names) for st in states]
        # round robin over states so each one is explored when the budget is short
        k = 0
        while len(cand) < max_evals and any(k < len(p) for p in per):
            for si, p in enumerate(per):
                if k < len(p) and len(cand) < max_evals:
                    nt, lab = p[k]; hs = hashlib.md5(nt.encode('latin-1')).digest()
                    if hs not in seen_src: seen_src.add(hs); cand.append((nt, states[si][2] + [lab]))
            k += 1
        if not cand: print('DEPTH', d, 'no candidates'); break
        res = [None] * len(cand)

        def lane(j):
            for i in range(j, len(cand), jobs):
                res[i] = evaluate(unit, addr, ilo, ihi, cand[i][0], base + j)
        with ThreadPoolExecutor(jobs) as ex: list(ex.map(lane, range(jobs)))
        pool = []
        for (nt, path), r in zip(cand, res):
            if r is None or r[2] in seen_code: continue
            seen_code.add(r[2]); pool.append((r[0], nt, path, r[1]))
        pool.sort(key=functools.cmp_to_key(lambda x, y: cmp(x, y)))
        fails = [c[1][-1] for c, r in zip(cand, res) if r is None]
        print('DEPTH %d: %d sites, %d failed to compile, %d distinct codes' % (d, len(cand), len(fails), len(pool)), flush=True)
        if fails and verbose: print('   failed:', ' '.join(sorted(set(fails))[:12]), flush=True)
        for x in pool[:width]: print('  ', x[0], ' > '.join(x[2]), 'EXACT' if x[3] else '', flush=True)
        if not pool: break
        states = [(x[0], x[1], x[2]) for x in pool[:width]]
        if cmp(pool[0], best) < 0: best = pool[0]
        ex = [x for x in pool if x[3]]
        if ex: exact = ex[0]; best = ex[0]; break
    return B, best, exact


def main():
    a = sys.argv[1:]
    unit = a[0]; unit = unit[4:] if unit.startswith(('game/', 'libs/')) else unit; addr = int(a[1], 16)
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    names = [n for n in opt('--rules', DEFAULT).split(',') if n]
    width = int(opt('--width', '8')); depth = int(opt('--depth', '3')); max_evals = int(opt('--max-evals', '400'))
    base = int(os.environ.get('FE_PFX_BASE', '8')); jobs = int(os.environ.get('FE_JOBS', '5'))
    path = fe.R + '/src/' + unit; t = open(path, encoding='latin-1').read()
    if '--list' in a:   # the depth-1 sites with their diffs, nothing compiled
        for nt, lab in gen(t, addr, names):
            print('==', lab)
            sys.stdout.writelines(l for l in difflib.unified_diff(t.splitlines(True), nt.splitlines(True), n=0)
                                  if not l.startswith(('---', '+++')))
        return
    r = beam(unit, addr, t, names, width, depth, max_evals, base, jobs)
    if r is None: sys.exit(3)
    B, best, exact = r
    print('BEST', best[0], ' > '.join(best[2]) or '(base)', 'EXACT' if best[3] else '')
    if opt('--json'):
        json.dump(dict(unit=unit, addr='%08X' % addr, base=B[0], best=best[0], path=best[2], exact=bool(best[3])), open(opt('--json'), 'w'))
    if '--diff' in a and best[2]:
        sys.stdout.writelines(difflib.unified_diff(t.splitlines(True), best[1].splitlines(True), 'a/src/' + unit, 'b/src/' + unit, n=2))
    if '--write' in a and best[2] and (best[3] if '--exact-only' in a else cmp(best, (B[0],)) < 0):
        open(path, 'w', encoding='latin-1').write(best[1]); print('WROTE', path)


if __name__ == '__main__':
    main()
