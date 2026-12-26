#!/usr/bin/env python3
"""reinline.py: re-inline hand-written helper bodies (AGENTS.md "hand-copied callee body"; MATCHING_GUIDE 4.0zi).

  reinline.py --helpers [NAME ..]                 list the collected helpers and their patterns
  reinline.py --sites <unit> <addr> [--rev]       list the sites of one function (helper body written out -> call)
  reinline.py --fn <unit> <addr> [--show N] [--rev]   sweep one function and print the ranked variants
  reinline.py --from FEALL.json OUTDIR [--skip A,..] [--rev]   sweep every non-exact function (img > 0) of a feall pass
                                                  (resumable, OUTDIR/log.jsonl, best variant per function as a .cpp)

Helpers are short function bodies with no implicit `this`: inline / __forceinline / MEASURED inline / static
definitions in src/**/*.h and src/**/*.cpp, and ORIGINAL-marked .cpp functions, whose body is one `return E;`,
`if (C) return A; return B;` (read as `C ? A : B`) or 1-4 expression statements (a trailing `return param;` is
dropped, so expand_rect is the four edge statements).  A nested helper call in a body is also expanded one level
(alt_at -> `map_loc(x, y)->climate >> 5` and `MapTiles[...].climate >> 5`).

Matching is on parsed expressions, not text: every statement of the host body is parsed (precedence climbing over
the masked tokens), so a site is a real subtree and the replacement cannot change how the operands bind.  Equal up
to parentheses, integer literal spelling, operand order of `== != & | ^ + *`, comparison mirrors (`a < b` == `b > a`),
a ternary with the negated condition and swapped arms, `(&E)->f` == `E.f`, and a pointer parameter used as `p->f`
binding `&X` for a host `X.f`.  Statement helpers match consecutive expression statements in order; `X += P` also
matches `X -= E` with P = `-E`, and a `+=`/`-=` statement whose parameter is otherwise unbound may be absent (P = 0:
`offset_rect(&area, 0, -thickness)` for two written-out `-=`).  Safety filters: a parameter used twice, or only
under `&&`/`||`/`?:`, needs a side-effect-free argument (no call, `++`, `--`, assignment), and a site with two
arguments holding calls is skipped (evaluation order).  `--rev` adds the reverse (a helper call written out).

Per function: every site alone, then pairs among the RI_TOP (12) best sites that do not hurt structure, capped at
RI_MAX2 (100).  Ranking and keep rule are cmpflip.py's: (EH depth distance, named-call distance, |frame - image|,
jcc/jmp/call/ret count distance, hunks, rows); a rows-only win that only cancels a reg-reg cmp swap is `regswap`.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1.  Screen only: check the argument and return types at each kept site, and
the image's instruction shape, then apply by hand and confirm with fe.py / recover measure."""
import sys, os, re, json, glob, collections
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, cmpflip, fnsweep
from rules import mask

R = fe.R
REV = '--rev' in sys.argv
cmpflip.MAX2 = int(os.environ.get('RI_MAX2', '100'))
cmpflip.TOP = int(os.environ.get('RI_TOP', '12'))

ASSIGN = cmpflip.ASSIGN
PREC = {'*': 13, '/': 13, '%': 13, '+': 12, '-': 12, '<<': 11, '>>': 11, '<': 10, '<=': 10, '>': 10, '>=': 10,
        '==': 9, '!=': 9, '&': 8, '^': 7, '|': 6, '&&': 5, '||': 4}
COMM = {'==', '!=', '&', '|', '^', '+', '*'}
MIRROR = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}
NEG = {'<': '>=', '>=': '<', '>': '<=', '<=': '>', '==': '!=', '!=': '=='}
PREFIX = {'-', '+', '!', '~', '*', '&', '++', '--'}
TYPEKW = {'int', 'char', 'short', 'long', 'unsigned', 'signed', 'const', 'void', 'float', 'double', 'bool', 'BOOL',
          'BYTE', 'WORD', 'DWORD', 'UINT', 'LPSTR', 'LPCSTR', 'LPVOID', 'struct', 'class', 'volatile', 'int8_t',
          'uint8_t', 'int16_t', 'uint16_t', 'int32_t', 'uint32_t', 'size_t', 'uint', 'LONG', 'HWND', 'HDC',
          '__int64', 'LPARAM', 'WPARAM'}
KW = {'if', 'while', 'for', 'switch', 'return', 'else', 'do', 'case', 'default', 'goto', 'break', 'continue',
      'sizeof', 'new', 'delete', 'throw', 'try', 'catch', 'operator', 'typedef', 'static', 'extern'}
IDENT = re.compile(r'[A-Za-z_]\w*$')


class N:
    """expression node: k kind, a first token, b end token (exclusive), op, ch children, v leaf text"""
    __slots__ = ('k', 'a', 'b', 'op', 'ch', 'v')

    def __init__(s, k, a, b, op=None, ch=(), v=None): s.k, s.a, s.b, s.op, s.ch, s.v = k, a, b, op, list(ch), v

    def __repr__(s): return show(s)


def show(n):
    if n.k == 'leaf': return n.v
    if n.k == 'par': return show(n.ch[0])
    if n.k == 'param': return '$' + n.v
    if n.k == 'bin': return '(%s %s %s)' % (show(n.ch[0]), n.op, show(n.ch[1]))
    if n.k == 'asg': return '%s %s %s' % (show(n.ch[0]), n.op, show(n.ch[1]))
    if n.k == 'un': return '%s%s' % (n.op, show(n.ch[0]))
    if n.k == 'post': return '%s%s' % (show(n.ch[0]), n.op)
    if n.k == 'cast': return '(%s)%s' % (n.v, show(n.ch[0]))
    if n.k == 'mem': return '%s%s%s' % (show(n.ch[0]), n.op, n.v)
    if n.k == 'idx': return '%s[%s]' % (show(n.ch[0]), show(n.ch[1]))
    if n.k == 'call': return '%s(%s)' % (show(n.ch[0]), ', '.join(show(c) for c in n.ch[1:]))
    if n.k == 'tern': return '(%s ? %s : %s)' % tuple(show(c) for c in n.ch)
    if n.k == 'comma': return '(%s, %s)' % (show(n.ch[0]), show(n.ch[1]))
    return '?'


class P:
    """precedence-climbing parser over a token list [(start, end, text)]"""

    def __init__(s, tk): s.tk = tk; s.n = len(tk)

    def t(s, i): return s.tk[i][2] if i < s.n else ''

    def close(s, i):
        """index of the bracket closing tk[i]"""
        o = s.t(i); c = {'(': ')', '[': ']', '{': '}'}[o]; d = 0
        for j in range(i, s.n):
            x = s.t(j)
            if x == o: d += 1
            elif x == c:
                d -= 1
                if d == 0: return j
        raise ValueError('unbalanced')

    def is_cast(s, i):
        j = s.close(i); inner = [s.t(k) for k in range(i + 1, j)]
        if not inner or not all(IDENT.match(x) or x in ('*', '::', '&') for x in inner): return False
        if any(x in KW for x in inner): return False
        nx = s.t(j + 1)
        typey = '*' in inner or inner[0] in TYPEKW or inner[-1] in TYPEKW or len(inner) > 1
        if IDENT.match(nx) and nx not in KW: return True
        if re.match(r'\d|["\']', nx): return True
        if nx == '(' or nx in ('!', '~'): return typey or len(inner) == 1 and inner[0][0].isupper()
        if nx in ('-', '*', '&', '+'): return typey
        return False

    def primary(s, i):
        x = s.t(i)
        if x == '(':
            if s.is_cast(i):
                j = s.close(i); u, e = s.unary(j + 1)
                return N('cast', i, e, ch=[u], v=' '.join(s.t(k) for k in range(i + 1, j))), e
            e, k = s.expr(i + 1, 1)
            if s.t(k) != ')': raise ValueError('paren')
            return N('par', i, k + 1, ch=[e]), k + 1
        if x == 'sizeof':
            if s.t(i + 1) == '(':
                j = s.close(i + 1); return N('leaf', i, j + 1, v=' '.join(s.t(k) for k in range(i, j + 1))), j + 1
            u, e = s.unary(i + 1); return N('un', i, e, op='sizeof ', ch=[u]), e
        if IDENT.match(x) and x not in KW or re.match(r'\d|\.\d', x) or x[:1] in '"\'':
            j = i + 1; v = x
            while s.t(j) == '::' and IDENT.match(s.t(j + 1)): v += '::' + s.t(j + 1); j += 2
            if x[:1] == '"':
                while s.t(j)[:1] == '"': j += 1
            if x == '::': pass
            return N('leaf', i, j, v=v), j
        if x == '::' and IDENT.match(s.t(i + 1)):
            return N('leaf', i, i + 2, v='::' + s.t(i + 1)), i + 2
        raise ValueError('primary %r' % x)

    def postfix(s, i):
        n, j = s.primary(i)
        while True:
            x = s.t(j)
            if x == '[':
                e, k = s.expr(j + 1, 1)
                if s.t(k) != ']': raise ValueError(']')
                n = N('idx', n.a, k + 1, ch=[n, e]); j = k + 1
            elif x == '(':
                args = []; k = j + 1
                if s.t(k) != ')':
                    while True:
                        e, k = s.expr(k, 2); args.append(e)
                        if s.t(k) == ',': k += 1; continue
                        break
                if s.t(k) != ')': raise ValueError('call)')
                n = N('call', n.a, k + 1, ch=[n] + args); j = k + 1
            elif x in ('.', '->') and IDENT.match(s.t(j + 1)):
                n = N('mem', n.a, j + 2, op=x, ch=[n], v=s.t(j + 1)); j += 2
            elif x in ('++', '--'):
                n = N('post', n.a, j + 1, op=x, ch=[n]); j += 1
            else: return n, j

    def unary(s, i):
        x = s.t(i)
        if x in PREFIX:
            u, e = s.unary(i + 1); return N('un', i, e, op=x, ch=[u]), e
        return s.postfix(i)

    def expr(s, i, minp):
        """minp 1 allows the comma operator, 2 an assignment, 3 a ternary"""
        L, j = s.unary(i)
        while True:
            x = s.t(j)
            if x in PREC and PREC[x] >= max(minp, 4):
                Rn, k = s.expr(j + 1, PREC[x] + 1); L = N('bin', L.a, k, op=x, ch=[L, Rn]); j = k
            elif x == '?' and minp <= 3:
                A, k = s.expr(j + 1, 1)
                if s.t(k) != ':': raise ValueError('?:')
                B, k = s.expr(k + 1, 3); L = N('tern', L.a, k, ch=[L, A, B]); j = k
            elif x in ASSIGN and minp <= 2:
                Rn, k = s.expr(j + 1, 2); L = N('asg', L.a, k, op=x, ch=[L, Rn]); j = k
            elif x == ',' and minp <= 1:
                Rn, k = s.expr(j + 1, 2); L = N('comma', L.a, k, ch=[L, Rn]); j = k
            else: return L, j


def try_expr(p, i, minp=1):
    try: return p.expr(i, minp)
    except (ValueError, IndexError, RecursionError, KeyError): return None, i


def statements(p, lo, hi):
    """parse every statement of tokens lo..hi: [(expression node, is_expression_statement, start, semicolon)]"""
    out = []; i = lo
    starts = [lo]; seen = set()
    while starts:
        i = starts.pop()
        while i < hi:
            if i in seen: break
            seen.add(i)
            x = p.t(i)
            if x in ('{', '}', ';'): i += 1; continue
            if x in ('if', 'while', 'switch') and p.t(i + 1) == '(':
                j = p.close(i + 1); e, k = try_expr(p, i + 2)
                if e is not None: out.append((e, False, i + 2, k))
                i = j + 1; continue
            if x == 'for' and p.t(i + 1) == '(':
                j = p.close(i + 1); k = i + 2
                for part in range(3):
                    e, k2 = try_expr(p, k)
                    if e is not None and p.t(k2) in (';', ')'): out.append((e, False, k, k2))
                    else: decl(p, k, j, out)
                    # next ';' at depth 0 inside the header
                    d = 0
                    while k < j:
                        y = p.t(k)
                        if y in '([': d += 1
                        elif y in ')]': d -= 1
                        elif y == ';' and d == 0: break
                        k += 1
                    k += 1
                i = j + 1; continue
            if x in ('else', 'do', 'try'): i += 1; continue
            if x == 'return':
                e, k = try_expr(p, i + 1)
                if e is not None: out.append((e, False, i + 1, k))
                i = skip_to(p, k if e is not None else i + 1, hi); continue
            if x == 'case':
                e, k = try_expr(p, i + 1, 4)
                i = k + 1 if p.t(k) == ':' else k + 1; continue
            if x == 'default' and p.t(i + 1) == ':': i += 2; continue
            if IDENT.match(x) and p.t(i + 1) == ':' : i += 2; continue
            if x in ('break', 'continue', 'goto'): i = skip_to(p, i, hi); continue
            if x == '#': i = skip_to(p, i, hi); continue
            e, k = try_expr(p, i)
            if e is not None and p.t(k) == ';':
                out.append((e, True, i, k)); i = k + 1; continue
            # a declaration (or something unparsed): parse after each depth-0 '=' and in brace initialisers
            k = decl(p, i, hi, out)
            i = k + 1
    return out


def skip_to(p, i, hi):
    d = 0
    while i < hi:
        y = p.t(i)
        if y in '([': d += 1
        elif y in ')]': d -= 1
        elif y == ';' and d <= 0: return i + 1
        elif y in '{}' and d <= 0: return i
        i += 1
    return i


def decl(p, i, hi, out):
    d = 0; k = i
    while k < hi:
        y = p.t(k)
        if y in '([': d += 1
        elif y in ')]': d -= 1
        elif y in ('{', '}') and d == 0: return k - 1 if y == '}' else k
        elif y == ';' and d <= 0: return k
        elif y == '=' and d == 0:
            e, k2 = try_expr(p, k + 1, 2)
            if e is not None: out.append((e, False, k + 1, k2)); k = k2; continue
        elif y == '(' and d == 1 and k > i and IDENT.match(p.t(k - 1)) and k - 2 >= i and IDENT.match(p.t(k - 2)):
            # `Type name(args)` / a call statement that did not parse whole
            e, k2 = try_expr(p, k + 1)
            if e is not None: out.append((e, False, k + 1, k2))
        k += 1
    return k


def walk(n):
    yield n
    for c in n.ch: yield from walk(c)


# ---------------------------------------------------------------- normalisation and matching

def norm(n):
    """strip parens; (&E)->f -> E.f; *&E -> E"""
    while n.k == 'par': n = n.ch[0]
    if n.k == 'mem' and n.op == '->':
        b = norm(n.ch[0])
        if b.k == 'un' and b.op == '&': return N('mem', n.a, n.b, op='.', ch=[b.ch[0]], v=n.v)
    if n.k == 'un' and n.op == '*':
        b = norm(n.ch[0])
        if b.k == 'un' and b.op == '&': return norm(b.ch[0])
    return n


def litval(v):
    m = re.fullmatch(r'(0[xX][0-9a-fA-F]+|\d+)[uUlL]*', v)
    if not m: return v
    return str(int(m.group(1), 16) if m.group(1)[:2].lower() == '0x' else int(m.group(1)))


class Ctx:
    def __init__(s, text, tk): s.text, s.tk = text, tk

    def src(s, n):
        n2 = n
        while n2.k == 'par': n2 = n2.ch[0]
        a = s.tk[n2.a][0]; b = s.tk[n2.b - 1][1]
        return ' '.join(s.text[a:b].split())


def canon(ctx, n):
    """canonical text of a host subtree, for comparing two bindings of one parameter"""
    return show(norm(n)) if ctx is None else re.sub(r'\s+', '', show(normdeep(n)))


def normdeep(n):
    n = norm(n)
    if not n.ch: return N(n.k, n.a, n.b, n.op, [], litval(n.v) if n.k == 'leaf' else n.v)
    return N(n.k, n.a, n.b, n.op, [normdeep(c) for c in n.ch], n.v)


def m(pn, hn, env, ctx, ptypes):
    """yield environments where pattern pn matches host hn; env maps param -> (text, node, kind)"""
    pn = norm(pn); hn = norm(hn)
    if pn.k == 'param':
        txt = ctx.src(hn); key = canon(ctx, hn)
        if pn.v in env:
            if env[pn.v][1] == key and env[pn.v][2] == 'v': yield env
            return
        e2 = dict(env); e2[pn.v] = (txt, key, 'v', hn); yield e2; return
    if pn.k == 'leaf':
        if hn.k == 'leaf' and litval(hn.v) == litval(pn.v): yield env
        return
    if pn.k == 'mem':
        if hn.k != 'mem' or hn.v != pn.v: return
        pb = norm(pn.ch[0])
        if pn.op == hn.op:
            yield from m(pb, hn.ch[0], env, ctx, ptypes); return
        if pn.op == '->' and hn.op == '.' and pb.k == 'param' and ptypes.get(pb.v) == '*':
            hb = hn.ch[0]; txt = '&' + par(ctx.src(hb)); key = '&' + canon(ctx, hb)
            if pb.v in env:
                if env[pb.v][1] == key: yield env
                return
            e2 = dict(env); e2[pb.v] = (txt, key, 'a', hb); yield e2
        return
    if pn.k != hn.k and not (pn.k == 'tern' and hn.k == 'tern'): return
    if pn.k in ('un', 'post'):
        if pn.op == hn.op: yield from m(pn.ch[0], hn.ch[0], env, ctx, ptypes)
        return
    if pn.k == 'cast':
        if pn.v.replace(' ', '') == hn.v.replace(' ', ''): yield from m(pn.ch[0], hn.ch[0], env, ctx, ptypes)
        return
    if pn.k == 'bin':
        if hn.op == pn.op:
            for e in m(pn.ch[0], hn.ch[0], env, ctx, ptypes): yield from m(pn.ch[1], hn.ch[1], e, ctx, ptypes)
        if pn.op in COMM and hn.op == pn.op or pn.op in MIRROR and hn.op == MIRROR[pn.op] and pn.op not in COMM:
            for e in m(pn.ch[0], hn.ch[1], env, ctx, ptypes): yield from m(pn.ch[1], hn.ch[0], e, ctx, ptypes)
        return
    if pn.k == 'asg':
        if hn.op == pn.op:
            for e in m(pn.ch[0], hn.ch[0], env, ctx, ptypes): yield from m(pn.ch[1], hn.ch[1], e, ctx, ptypes)
        elif {pn.op, hn.op} == {'+=', '-='} and norm(pn.ch[1]).k == 'param':
            pv = norm(pn.ch[1]).v
            for e in m(pn.ch[0], hn.ch[0], env, ctx, ptypes):
                txt = '-' + par(ctx.src(hn.ch[1])); key = '-' + canon(ctx, hn.ch[1])
                if pv in e:
                    if e[pv][1] == key: yield e
                    continue
                e2 = dict(e); e2[pv] = (txt, key, 'n', hn.ch[1]); yield e2
        return
    if pn.k == 'tern':
        if hn.k != 'tern': return
        for e in m(pn.ch[0], hn.ch[0], env, ctx, ptypes):
            for e2 in m(pn.ch[1], hn.ch[1], e, ctx, ptypes): yield from m(pn.ch[2], hn.ch[2], e2, ctx, ptypes)
        pc = norm(pn.ch[0])
        if pc.k == 'bin' and pc.op in NEG:
            neg = N('bin', pc.a, pc.b, op=NEG[pc.op], ch=pc.ch)
            for e in m(neg, hn.ch[0], env, ctx, ptypes):
                for e2 in m(pn.ch[1], hn.ch[2], e, ctx, ptypes): yield from m(pn.ch[2], hn.ch[1], e2, ctx, ptypes)
        return
    if len(pn.ch) != len(hn.ch) or pn.op != hn.op or (pn.v != hn.v): return

    def rec(k, e):
        if k == len(pn.ch): yield e; return
        for e2 in m(pn.ch[k], hn.ch[k], e, ctx, ptypes): yield from rec(k + 1, e2)
    yield from rec(0, env)


def par(s):
    return s if re.fullmatch(r'[\w.\[\]>-]+|&?[\w.]+', s) and '-' not in s.replace('->', '') else '(' + s + ')'


# ---------------------------------------------------------------- helpers

MARK = re.compile(r'// ORIGINAL: 0x([0-9A-F]{8}) ')
DEFRE = re.compile(r'^(?P<pre>(?:[A-Za-z_][\w:<>]*[\s\*&]+)+?)(?P<name>[A-Za-z_]\w*)\s*\((?P<params>[^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*(?:const\s*)?\{', re.M)


def tokenize(t, mt=None):
    mt = mt if mt is not None else mask(t)
    mt = re.sub(r'(?m)^[ \t]*#.*$', lambda x: ' ' * len(x.group(0)), mt)
    return cmpflip.tokens(mt, 0, len(mt))


def parse_params(s):
    out = []
    s = s.strip()
    if s in ('', 'void'): return out
    for x in s.split(','):
        x = re.sub(r'=.*', '', x).strip()
        mm = re.search(r'([A-Za-z_]\w*)\s*(\[\s*\w*\s*\])?$', x)
        if not mm: return None
        kind = '*' if '*' in x or mm.group(2) else ('&' if '&' in x else 'v')
        out.append((mm.group(1), kind, x[:mm.start()].strip()))
    return out


def body_patterns(body_tk, params):
    """[(kind 'e'|'s', pattern nodes)] of one helper body (tokens without the outer braces)"""
    names = {p[0] for p in params}
    tk = list(body_tk); p = P(tk)
    try:
        st = []; i = 0
        while i < len(tk):
            x = p.t(i)
            if x == 'return':
                e, k = p.expr(i + 1, 1)
                if p.t(k) != ';': return []
                st.append(('ret', e)); i = k + 1
            elif x == 'if' and p.t(i + 1) == '(':
                j = p.close(i + 1); c, k = p.expr(i + 2, 1)
                if k != j: return []
                k = j + 1; br = p.t(k) == '{'
                if br: k += 1
                if p.t(k) != 'return': return []
                e, k = p.expr(k + 1, 1)
                if p.t(k) != ';': return []
                k += 1
                if br:
                    if p.t(k) != '}': return []
                    k += 1
                st.append(('if', c, e)); i = k
            elif x == ';': i += 1
            else:
                e, k = p.expr(i, 1)
                if p.t(k) != ';': return []
                st.append(('s', e)); i = k + 1
    except (ValueError, IndexError, RecursionError, KeyError):
        return []

    def mark(n):
        n = N(n.k, n.a, n.b, n.op, [mark(c) for c in n.ch], n.v)
        if n.k == 'leaf' and n.v in names: return N('param', n.a, n.b, v=n.v)
        return n
    if len(st) == 1 and st[0][0] == 'ret': return [('e', mark(st[0][1]))]
    if len(st) >= 2 and all(x[0] == 'if' for x in st[:-1]) and st[-1][0] == 'ret':
        e = mark(st[-1][1])
        for x in reversed(st[:-1]): e = N('tern', 0, 0, ch=[mark(x[1]), mark(x[2]), e])
        return [('e', e)]
    if st and all(x[0] == 's' for x in st[:-1]) and (st[-1][0] == 's' or st[-1][0] == 'ret' and norm(st[-1][1]).k == 'leaf'
                                                     and norm(st[-1][1]).v in names) and 1 <= len(st) <= 5:
        ss = [mark(x[1]) for x in st if x[0] == 's']
        if 1 <= len(ss) <= 4 and all(x.k in ('asg', 'call', 'post', 'un') for x in ss): return [('s', ss)]
    return []


def collect_helpers(names=None):
    files = sorted([q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.h', recursive=True)] + [q for d in ('/game/', '/libs/') for q in glob.glob(R + d + '**/*.cpp', recursive=True)])
    out = {}
    for f in files:
        t = open(f, encoding='latin-1').read(); mt = mask(t)
        hdr = f.endswith('.h')
        for d in DEFRE.finditer(mt):
            pre = d.group('pre'); name = d.group('name')
            if name in KW or '::' in pre or name in ('main',): continue
            if names and name not in names: continue
            ln = t.count('\n', 0, d.start())
            back = t[max(0, d.start() - 400):d.start()].split('\n')[-4:]
            marked = any(MARK.search(b) for b in back)
            inl = re.search(r'\b(inline|__forceinline|static)\b', pre)
            if not (inl or marked or hdr and 'inline' in pre): continue
            if re.search(r'\b(class|struct|return|else|new|delete)\b', pre): continue
            # inside a class body (member defined in the class): skip (implicit this)
            prm = parse_params(d.group('params'))
            if prm is None: continue
            ob = d.end() - 1; tk = tokenize(t[ob:], mt[ob:])
            dpt = 0; endk = None
            for k, x in enumerate(tk):
                if x[2] == '{': dpt += 1
                elif x[2] == '}':
                    dpt -= 1
                    if dpt == 0: endk = k; break
            if endk is None or endk > 80: continue
            body = tk[1:endk]
            if class_scope(mt, d.start()): continue
            pats = body_patterns(body, prm)
            if not pats: continue
            ret = re.sub(r'\b(MEASURED|inline|__forceinline|static|__cdecl|__stdcall|__fastcall|extern)\b', '', pre).strip()
            out.setdefault(name, []).append(dict(name=name, file=os.path.relpath(f, R), line=ln + 1, params=prm,
                                                 pats=pats, ret=ret, header=hdr, marked=marked,
                                                 local=not hdr and bool(re.search(r'\bstatic\b', pre))))
    # one level of nested helper expansion inside expression patterns
    for name, defs in out.items():
        for h in defs:
            extra = []
            for kind, pat in h['pats']:
                if kind != 'e': continue
                x = expand_nested(pat, out, name)
                if x is not None: extra.append(('e', x))
            h['pats'] += extra
    return out


def class_scope(mt, pos):
    """True when pos sits inside a class/struct body"""
    d = 0; i = pos - 1; lim = max(0, pos - 200000)
    while i > lim:
        c = mt[i]
        if c == '}': d += 1
        elif c == '{':
            if d == 0:
                head = mt[max(0, i - 300):i]
                return bool(re.search(r'\b(class|struct|union)\s+[\w\s:,<>]*$', head.split(';')[-1].split('}')[-1]))
            d -= 1
        i -= 1
    return False


def expand_nested(pat, helpers, self):
    hit = [False]

    def sub(n, env=None):
        if n.k == 'param' and env is not None and n.v in env: return env[n.v]
        if n.k == 'call' and norm(n.ch[0]).k == 'leaf' and env is None:
            nm = norm(n.ch[0]).v
            if nm != self and nm in helpers and len(helpers[nm]) == 1:
                h = helpers[nm][0]
                ep = [p for k, p in h['pats'] if k == 'e']
                if ep and len(h['params']) == len(n.ch) - 1:
                    env2 = {h['params'][i][0]: N('par', 0, 0, ch=[sub(n.ch[i + 1])]) for i in range(len(h['params']))}
                    hit[0] = True
                    return N('par', 0, 0, ch=[sub(ep[0], env2)])
        return N(n.k, n.a, n.b, n.op, [sub(c, env) for c in n.ch], n.v)
    x = sub(pat)
    return x if hit[0] else None


# ---------------------------------------------------------------- sites

def impure(n):
    for x in walk(n):
        if x.k == 'call' or x.k in ('post',) or x.k == 'un' and x.op in ('++', '--') or x.k == 'asg': return True
    return False


def has_call(n): return any(x.k == 'call' for x in walk(n))


def cond_params(pat):
    """params whose every use is under a short-circuit or ternary arm; params used more than once"""
    uses = collections.Counter(); uncond = set()

    def go(n, cond):
        if n.k == 'param':
            uses[n.v] += 1
            if not cond: uncond.add(n.v)
            return
        if n.k == 'bin' and n.op in ('&&', '||'):
            go(n.ch[0], cond); go(n.ch[1], True); return
        if n.k == 'tern':
            go(n.ch[0], cond); go(n.ch[1], True); go(n.ch[2], True); return
        for c in n.ch: go(c, cond)
    for x in (pat if isinstance(pat, list) else [pat]): go(x, False)
    return {k for k in uses if k not in uncond}, {k for k, v in uses.items() if v > 1}


def safe(env, pat, h):
    cond, multi = cond_params(pat)
    calls = 0
    for nm, (txt, key, kind, node) in env.items():
        if (nm in cond or nm in multi) and impure(node): return False
        if nm in cond and not re.fullmatch(r'-?\w+', txt): return 'cond'
        calls += has_call(node)
    return calls <= 1


def host_parse(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = mask(t)
    b = mt.find('{', mt.find('\n', lo))
    if b < 0 or b > hi: return None
    body = re.sub(r'(?m)^[ \t]*#.*$', lambda x: ' ' * len(x.group(0)), mt[b:hi])
    mt2 = mt[:b] + body + mt[hi:]
    tk = cmpflip.tokens(mt2, b, hi)
    p = P(tk)
    st = statements(p, 1, len(tk))
    return tk, p, st


def sites(t, addr, helpers=None):
    helpers = helpers if helpers is not None else HELPERS
    hp = host_parse(t, addr)
    if hp is None: return []
    tk, p, st = hp; ctx = Ctx(t, tk)
    host_name = None
    nodes = {}
    for e, isst, a, k in st:
        for x in walk(e): nodes.setdefault((x.a, x.b), x)
    out = []; seen = set()
    lo_, hi_, _, _ = fnsweep.span(t, addr); l0, l1 = t.count('\n', 0, lo_) + 1, t.count('\n', 0, hi_) + 1
    for name, defs in helpers.items():
        h = defs[0]
        if CUR_UNIT and all(d['local'] and d['file'] != CUR_UNIT for d in defs): continue
        if any(l0 <= d['line'] <= l1 and t.startswith(open(R + '/' + d['file'], encoding='latin-1').read()[:200]) for d in defs): continue
        ptypes = {q[0]: q[1] for q in h['params']}
        for kind, pat in h['pats']:
            if kind == 'e':
                pn = norm(pat)
                for (a, b), hn in nodes.items():
                    if hn.k == 'par': continue
                    hk = norm(hn)
                    if hk.k != pn.k and not (pn.k == 'param'): continue
                    if pn.k == 'leaf' or pn.k == 'param': continue
                    for env in m(pn, hk, {}, ctx, ptypes):
                        if not all(q[0] in env for q in h['params']): continue
                        sf = safe(env, pat, h)
                        if sf is False: break
                        if constant(env, pat): break
                        # do not replace the helper's own call or the body of the host itself
                        call = '%s(%s)' % (name, ', '.join(strip_par(env[q[0]][0]) for q in h['params']))
                        s0, e0 = tk[a][0], tk[b - 1][1]
                        if (s0, e0) in seen: break
                        seen.add((s0, e0))
                        ln = t.count('\n', 0, s0) + 1
                        out.append((s0, e0, call, '%s@%d%s' % (name, ln, '?' if sf == 'cond' else '')))
                        break
            else:
                out += stmt_sites(t, tk, st, name, h, pat, ctx, ptypes, seen)
        if REV:
            for (a, b), hn in nodes.items():
                if hn.k == 'call' and norm(hn.ch[0]).k == 'leaf' and norm(hn.ch[0]).v == name and len(hn.ch) - 1 == len(h['params']):
                    ep = [q for k_, q in h['pats'] if k_ == 'e']
                    if not ep: continue
                    env = {h['params'][i][0]: par(ctx.src(hn.ch[i + 1])) for i in range(len(h['params']))}
                    if any(impure(hn.ch[i + 1]) for i in range(len(h['params']))): continue
                    s0, e0 = tk[a][0], tk[b - 1][1]
                    out.append((s0, e0, '(' + render(ep[0], env) + ')', 'x:%s@%d' % (name, t.count('\n', 0, s0) + 1)))
    out.sort()
    seenl = collections.Counter(); res = []
    for s_, e_, r_, l_ in out:
        seenl[l_] += 1
        res.append((s_, e_, r_, l_ if seenl[l_] == 1 else '%s.%d' % (l_, seenl[l_])))
    return res


def strip_par(s):
    s = s.strip()
    while s.startswith('(') and s.endswith(')'):
        d = 0; ok = True
        for i, c in enumerate(s):
            d += c == '('; d -= c == ')'
            if d == 0 and i < len(s) - 1: ok = False; break
        if not ok: break
        s = s[1:-1].strip()
    return s


def render(n, env):
    if n.k == 'param': return env[n.v]
    if n.k == 'leaf': return n.v
    if n.k == 'par': return '(' + render(n.ch[0], env) + ')'
    if n.k == 'bin': return '%s %s %s' % (render(n.ch[0], env), n.op, render(n.ch[1], env))
    if n.k == 'asg': return '%s %s %s' % (render(n.ch[0], env), n.op, render(n.ch[1], env))
    if n.k == 'un': return n.op + render(n.ch[0], env)
    if n.k == 'post': return render(n.ch[0], env) + n.op
    if n.k == 'cast': return '(%s)%s' % (n.v, render(n.ch[0], env))
    if n.k == 'mem': return render(n.ch[0], env) + n.op + n.v
    if n.k == 'idx': return '%s[%s]' % (render(n.ch[0], env), render(n.ch[1], env))
    if n.k == 'call': return '%s(%s)' % (render(n.ch[0], env), ', '.join(render(c, env) for c in n.ch[1:]))
    if n.k == 'tern': return '%s ? %s : %s' % tuple(render(c, env) for c in n.ch)
    if n.k == 'comma': return '%s, %s' % (render(n.ch[0], env), render(n.ch[1], env))
    return '?'


def stmt_sites(t, tk, st, name, h, pats, ctx, ptypes, seen):
    out = []
    es = [(e, a, k) for e, isst, a, k in st if isst]
    es.sort(key=lambda x: x[1])
    pos = {x[1]: i for i, x in enumerate(es)}
    for i0 in range(len(es)):
        def rec(pi, hi_, env, used):
            if pi == len(pats):
                yield env, used; return
            pn = norm(pats[pi])
            # an absent `X += P` statement: P = 0
            if pn.k == 'asg' and pn.op in ('+=', '-=') and norm(pn.ch[1]).k == 'param' and used:
                pv = norm(pn.ch[1]).v
                if pv not in env or env[pv][1] == '0':
                    e2 = dict(env); e2[pv] = ('0', '0', 'z', None)
                    yield from rec(pi + 1, hi_, e2, used)
            if hi_ < len(es) and (not used or es[hi_][1] == es[used[-1]][2] + 1):
                for e2 in m(pn, es[hi_][0], env, ctx, ptypes):
                    yield from rec(pi + 1, hi_ + 1, e2, used + [hi_])
        for env, used in rec(0, i0, {}, []):
            if not used or used[0] != i0: continue
            if not all(q[0] in env for q in h['params']): continue
            if any(v[2] == 'z' for v in env.values()) and len(used) < 2: continue
            nodes = {k: v for k, v in env.items() if v[3] is not None}
            if safe(nodes, pats, h) is False: continue
            a = es[used[0]][1]; k = es[used[-1]][2]
            s0, e0 = tk[a][0], tk[k][1]
            if (s0, e0) in seen: continue
            seen.add((s0, e0))
            call = '%s(%s);' % (name, ', '.join(strip_par(env[q[0]][0]) for q in h['params']))
            out.append((s0, e0, call, '%s@%d' % (name, t.count('\n', 0, s0) + 1)))
            break
    return out


HELPERS = None
CUR_UNIT = None


def constant(env, pat):
    """every argument a literal and the body reads nothing else: the site folds either way"""
    if not all(v[3] is not None and all(x.k == 'leaf' and re.match(r'\d', x.v) or x.k not in ('leaf', 'call', 'param')
                                        for x in walk(v[3])) for v in env.values()): return False
    return all(x.k != 'leaf' or re.match(r'\d', x.v) for x in walk(pat))


def load(names=None):
    global HELPERS
    HELPERS = collect_helpers(names)
    return HELPERS


def main():
    global CUR_UNIT
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    if '--helpers' in a:
        names = [x for x in a[a.index('--helpers') + 1:] if not x.startswith('--')]
        hs = load(names or None)
        for nm, defs in sorted(hs.items()):
            h = defs[0]
            print('%-28s %-34s %s' % (nm, '%s:%d' % (h['file'], h['line']), ' | '.join(
                (show(p) if k == 'e' else '; '.join(show(x) for x in p)) for k, p in h['pats'])[:160]))
        print(len(hs), 'helpers')
        return
    load()
    # a helper never matches inside itself: drop helpers defined at the host's marker
    if '--sites' in a:
        i = a.index('--sites'); unit, addr = a[i + 1], a[i + 2]
        unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
        CUR_UNIT = unit
        t = open(R + '/' + unit, encoding='latin-1').read()
        for s, e, rep, lab in sites(t, int(addr, 16)): print('%-26s %-50s -> %s' % (lab, ' '.join(t[s:e].split())[:50], rep))
        return
    cmpflip.sites = sites
    lanes = cmpflip.lanes_env()
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = a[i + 1], a[i + 2]
        unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
        CUR_UNIT = unit
        rec = cmpflip.sweep_fn(unit, addr, lanes, show=int(opt('--show', '12')))
        print('best', rec.get('best'), rec.get('key'), 'exact', rec.get('exact'))
        return
    skip = set(x.upper().replace('0X', '') for x in (opt('--skip', '') or '').split(',') if x)
    outd = a[a.index('--from') + 2]
    work = [(x['unit'], x['addr']) for x in json.load(open(opt('--from'))) if not x['exact'] and x.get('img', 0) > 0]
    os.makedirs(outd, exist_ok=True)
    logp = outd + '/log.jsonl'; done = set()
    if os.path.exists(logp):
        for l in open(logp): done.add(tuple(json.loads(l)['fn']))
    fe.compile_cmd(work[0][0])
    for unit, addr in work:
        if (unit, addr) in done or addr.upper().replace('0X', '') in skip: continue
        CUR_UNIT = unit
        try:
            rec = cmpflip.sweep_fn(unit, addr, lanes)
        except Exception as e:
            rec = dict(fn=[unit, addr], error=repr(e)[:200])
        text = rec.pop('text', None)
        if text:
            open('%s/%s_%s.cpp' % (outd, addr, re.sub(r'[^\w+]', '_', rec['best'])), 'w', encoding='latin-1').write(text)
        print(unit, addr, rec.get('n1'), rec.get('n2'), rec.get('base'), '->', rec.get('key'), rec.get('best'),
              'EXACT' if rec.get('exact') else '', flush=True)
        open(logp, 'a').write(json.dumps(rec) + '\n')


if __name__ == '__main__':
    sys.setrecursionlimit(5000)
    main()
