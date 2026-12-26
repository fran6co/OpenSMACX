#!/usr/bin/env python3
"""xgen.py: extra rewrite generators pooled by search.py (vc6alloc v10, 2026-11-28, r44-a).

  xgen.py --sites <unit> <addr> [--gens cw,acc,opswap,incf]      list the sites (no compile)

Families (each site behaviour-identical by construction; candidates are (label, [(s, e, rep)]) patches):
  cw      callwrap.py's identity-inline sites (MATCHING_GUIDE 4.0zi): E `(a * b)` -> `cw_id(a * b)`, R a call result,
          A a call argument with an operator, C a comparison holding a call -> `cw_lt(..)`. Needs callwrap.PROBE in
          the text (`probe(t)`; search.py inserts it once into the base, so the symbol counter is the same for
          every candidate).
  acc     accobj.py's accessor probes: obj `X.f` -> `acc_obj_probe(X).f`, val a member/subscript rvalue chain ->
          `acc_val_probe(..)`, glob a header global -> `acc_val_probe(G)`, sum `a + b + c` -> `acc_val_probe(a + b)
          + c`. Needs accobj.PROBE (also inserted by `probe`).
  opswap  commutative operand order of `+ * & | ^` (not compares: cmpflip's): `a OP b` -> `b OP a`, both operands
          free of calls, assignments and increments, neither side a same-precedence chain (no reassociation, so
          float sums keep their tree), no pointer-declaration look-alike. VC6 keys commutative operands by symbol
          number / value number (BACKEND 32, 40); the source order is the tie-break when the keys are equal.
  swrap   a call statement `f(a, b + c);` / `X.f(..);` / `p->f(..);` moved into a new inline template defined just
          before the function (`template <class T0, ..> inline void sw_L<n>(T0 p0, ..) { f(p0, ..); }`): every
          argument (and the object) becomes an inline parameter, i.e. a named candidate of the allocator instead of
          an expression temporary (the StatusWin / Console::upgrade lever, README v8 round 5). Arguments are
          evaluated as before (right to left, all before the call). A WIN is a lead for an original helper.
  keepdecl  denamesweep's `before`/all (every use of `T v = E;` written as E) with the declaration KEPT: v is dead,
          the value is computed at the declaration as an anonymous CSE that the in-place uses share (base_yield
          0x004E80B0, r44-a: exact only this way; the declaration removed, or kept as `(void)E`, `= 0`, `= part of
          E`, is not). A `// WORKAROUND(decl)` stand-in when kept.
  incf    statement increments `x++;` / `++x;` / `x += 1;` / `x = x + 1;` (and `--`) respelled as each other.

The cw_*/acc_* results are leads (where an inline level sits), never landable as is: find the original helper or land
it as `// WORKAROUND(inline): <evidence>`."""
import sys, os, re
H = os.path.dirname(os.path.abspath(__file__))
A_ = os.path.dirname(H)
T_ = os.path.dirname(A_)
for p in (H, A_, T_):
    if p not in sys.path:
        sys.path.insert(0, p)
_cwd = os.getcwd()
import fnsweep
import callwrap as CW
import accobj as AO
import cmpflip as CF
os.chdir(_cwd)

XGENS = ['cw', 'acc', 'opswap', 'incf', 'swrap', 'keepdecl']


PROBE_TAG = ' // xgen-probe'


def _probe_lines(t):
    """the probe template definitions, one per line, minus those whose name the unit already defines (a landed
    stand-in such as basewin's acc_val_probe or reports' cw_gt: a second definition does not compile)"""
    out = []
    for l in CW.PROBE.split('\n') + ['extern "C++" { template <class T> inline T &acc_obj_probe(T &o) { return o; } }',
                                     'extern "C++" { template <class T> inline T acc_val_probe(const T &v) { return v; } }']:
        n = re.search(r'(\w+)\s*\(', l[l.index('inline'):]).group(1)
        if not re.search(r'inline[^\n;{]*\b%s\s*\(' % n, t):
            out.append(l + PROBE_TAG)
    return out


def probe(t):
    """insert both probe sets after the last #include (once)"""
    if PROBE_TAG in t:
        return t
    L = t.split('\n')
    # the last file-scope #include: an include inside a data initializer (mapwin.cpp's `{` / `#include "x.inc"` /
    # `};` tables) is preceded by an opening brace or a comma
    inc = max([i for i, l in enumerate(L[:400]) if l.startswith('#include')
               and not (i and L[i - 1].rstrip().endswith(('{', ',')))] or [0])
    L[inc + 1:inc + 1] = _probe_lines(t)
    return '\n'.join(L)


def deprobe(t):
    """the text without the probe declarations `probe` inserted"""
    if PROBE_TAG in t:
        return '\n'.join(l for l in t.split('\n') if not l.endswith(PROBE_TAG))
    return t.replace(CW.PROBE + '\n', '', 1).replace(AO.PROBE + '\n', '', 1)


def _line(t, p):
    return t.count('\n', 0, p) + 1


def body(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr)
    m = AO.mask(t)
    b = m.find('{', m.find('\n', lo))
    if b < 0 or b > hi:
        return None
    return lo, hi, b


# ------------------------------------------------------------------------------------------------ cw / acc
def cw_sites(t, addr, kinds='ERAC'):
    out = []
    for s, e, rep, lab, helper in CW.sites(t, addr, kinds):
        if helper:
            continue
        out.append(('cw:' + lab, [(s, e, rep)]))
    return out


_GLOBS = None


def acc_sites(t, addr, kinds=('obj', 'val', 'glob', 'sum')):
    global _GLOBS
    if _GLOBS is None:
        _GLOBS = AO.globals_set()
    r = body(t, addr)
    if r is None:
        return []
    lo, hi, b = r
    sym_line = t[lo:b]
    member_fn = '::' in sym_line.split('(')[0]
    src = t[b:hi]
    out = []
    seen = set()
    for kd, x, y, rep in AO.scan(src, _GLOBS, set(kinds), member_fn):
        k = (x, y, rep)
        if k in seen:
            continue
        seen.add(k)
        out.append(('acc:%s@L%d' % (kd, _line(t, b + x)), [(b + x, b + y, rep)]))
    return out


# ------------------------------------------------------------------------------------------------ opswap
PREC = {'*': 13, '/': 13, '%': 13, '+': 12, '-': 12, '<<': 11, '>>': 11, '<': 10, '<=': 10, '>': 10, '>=': 10,
        '==': 9, '!=': 9, '&': 8, '^': 7, '|': 6, '&&': 5, '||': 4}
COMM = {'+', '*', '&', '|', '^'}
UNARY_OK = {'-', '+', '*', '&', '!', '~'}
HARD_STOP = {',', ';', '{', '}', '?', ':', '='} | set(CF.ASSIGN) | set(CF.KW_STOP) | {'case', 'default', 'sizeof'}
ENDS = re.compile(r'[\w\])]$')
TYPEWORDS = {'int', 'char', 'short', 'long', 'unsigned', 'signed', 'float', 'double', 'void', 'BYTE', 'WORD', 'DWORD',
             'BOOL', 'const', 'struct', 'class', 'uint8_t', 'uint16_t', 'uint32_t', 'int8_t', 'int16_t', 'int32_t'}


def _binary(tk, i):
    """is tk[i] (an operator that can be unary) used as a binary operator?"""
    if i == 0:
        return False
    p = tk[i - 1][2]
    return bool(ENDS.search(p)) and p not in CF.KW_STOP and p not in ('case', 'sizeof')


def _left(tk, k, prec):
    """first token index of the left operand of the binary operator at k, or None (refuse)"""
    i = k - 1
    d = 0
    first = None
    while i >= 0:
        s = tk[i][2]
        if s in ')]':
            d += 1
        elif s in '([':
            if d == 0:
                break
            d -= 1
        elif d == 0:
            if s in HARD_STOP or s == '{':
                break
            if s in PREC and (s not in UNARY_OK or _binary(tk, i)):
                if PREC[s] < prec:
                    break
                return None          # same or higher precedence chain to the left: a reassociation, refuse
        first = i
        i -= 1
    if d or first is None:
        return None
    return first


def _right(tk, k, prec):
    i = k + 1
    d = 0
    last = None
    n = len(tk)
    while i < n:
        s = tk[i][2]
        if s in '([':
            d += 1
        elif s in ')]':
            if d == 0:
                break
            d -= 1
        elif d == 0:
            if s in HARD_STOP:
                break
            if s in PREC and (s not in UNARY_OK or _binary(tk, i)) and last is not None:
                if PREC[s] < prec:
                    break
                if PREC[s] == prec:
                    return None      # a chain `a OP b OP c`: refuse
                # a tighter operator: part of the right operand
        last = i
        i += 1
    if d or last is None:
        return None
    return last


def _pure(tk, a, b):
    for j in range(a, b + 1):
        s = tk[j][2]
        if s in ('++', '--') or s in CF.ASSIGN or s in ('new', 'delete', 'operator', 'template'):
            return False
        if re.match(r'[A-Za-z_]\w*$', s) and j + 1 <= b and tk[j + 1][2] == '(' and s not in ('sizeof',):
            return False
    return True


def opswap_sites(t, addr):
    tk, mt = CW.body_tokens(t, addr)
    if not tk:
        return []
    out = []
    for k in range(1, len(tk) - 1):
        s = tk[k][2]
        if s not in COMM or not _binary(tk, k):
            continue
        if tk[k - 1][2] == 'operator':
            continue
        prec = PREC[s]
        a = _left(tk, k, prec)
        b = _right(tk, k, prec)
        if a is None or b is None:
            continue
        # a pointer declaration look-alike: `T * p` / `T & r` at statement start
        if s in ('*', '&') and a == k - 1 and (tk[a][2] in TYPEWORDS or (a and tk[a - 1][2] in (';', '{', '}', ')'))):
            continue
        if not (_pure(tk, a, k - 1) and _pure(tk, k + 1, b)):
            continue
        ls, le = tk[a][0], tk[k - 1][1]
        rs, re_ = tk[k + 1][0], tk[b][1]
        lt, rt = ' '.join(t[ls:le].split()), ' '.join(t[rs:re_].split())
        if '//' in lt or '//' in rt or '/*' in lt or '/*' in rt or '#' in lt or '#' in rt:
            continue
        if lt == rt:
            continue
        # a right operand that starts with a unary operator after the swap is fine; a left one that is a cast
        # `(T)x` stays a cast
        out.append(('opswap:%s@L%d' % (s, _line(t, tk[k][0])), [(ls, re_, '%s %s %s' % (rt, s, lt))]))
    return out


# ------------------------------------------------------------------------------------------------ incf
INC = re.compile(r'(?m)(?<=[;{}\n])([ \t]*)(?:(?P<a>[A-Za-z_][\w\.\[\]>-]*?)\s*(?P<op1>\+\+|--)|(?P<op2>\+\+|--)\s*(?P<b>'
                 r'[A-Za-z_][\w\.\[\]>-]*?)|(?P<c>[A-Za-z_][\w\.\[\]>-]*?)\s*(?P<op3>\+=|-=)\s*1|(?P<d>[A-Za-z_][\w\.\[\]>-]*?)'
                 r'\s*=\s*(?P=d)\s*(?P<op4>[+-])\s*1)[ \t]*;')


def incf_sites(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr)
    m = AO.mask(t)
    out = []
    for x in INC.finditer(m, lo, hi):
        if x.group('a'):
            v, plus = x.group('a'), x.group('op1') == '++'
        elif x.group('b'):
            v, plus = x.group('b'), x.group('op2') == '++'
        elif x.group('c'):
            v, plus = x.group('c'), x.group('op3') == '+='
        else:
            v, plus = x.group('d'), x.group('op4') == '+'
        if v in ('return', 'else', 'case', 'goto'):
            continue
        s, e = x.start() + len(x.group(1)), x.end()
        cur = ' '.join(t[s:e].split())
        o = '+' if plus else '-'
        forms = ['%s%s%s;' % (v, o, o), '%s%s%s;' % (o, o, v), '%s %s= 1;' % (v, o), '%s = %s %s 1;' % (v, v, o)]
        for f in forms:
            if f.replace(' ', '') == cur.replace(' ', ''):
                continue
            out.append(('incf:%s@L%d' % (f, _line(t, s)), [(s, e, f)]))
    return out


def swrap_sites(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr)
    tk, mt = CW.body_tokens(t, addr)
    if not tk:
        return []
    out = []
    for st, nm, o, c in CW.calls(tk):
        prev = tk[st - 1][2] if st else ';'
        nxt = tk[c + 1][2] if c + 1 < len(tk) else ''
        if nxt != ';' or prev not in (';', '{', '}', 'else', ':'):
            continue
        if prev == ':' and st >= 2 and tk[st - 2][2] == ':':
            continue
        name = tk[nm][2]
        obj = None
        if nm > st:
            if nm - st < 2 or tk[nm - 1][2] not in ('.', '->'):
                continue
            os_, oe = tk[st][0], tk[nm - 2][1]
            obj = (' '.join(t[os_:oe].split()), tk[nm - 1][2])
            if obj[0] == 'this' or '(' in obj[0]:
                continue
        ar = CW.args(tk, o, c)
        argv = [' '.join(t[tk[a_][0]:tk[b_][1]].split()) for a_, b_ in ar]
        if any('//' in x or '/*' in x or '#' in x for x in argv) or (obj and '//' in obj[0]):
            continue
        if not argv and not obj:
            continue
        ln = _line(t, tk[st][0])
        hn = 'sw_L%d' % ln
        params, pv = [], []
        if obj:
            params.append('O &o' if obj[1] == '.' else 'O o')
            pv.append(obj[0])
        params += ['T%d p%d' % (i, i) for i in range(len(argv))]
        pv += argv
        tparams = (['class O'] if obj else []) + ['class T%d' % i for i in range(len(argv))]
        call = ('o%s%s' % (obj[1], name) if obj else name) + '(%s)' % ', '.join('p%d' % i for i in range(len(argv)))
        helper = 'template <%s> inline void %s(%s) { %s; }\n' % (', '.join(tparams), hn, ', '.join(params), call)
        out.append(('swrap:%s@L%d' % (name, ln), [(lo, lo, helper), (tk[st][0], tk[c][1], '%s(%s)' % (hn, ', '.join(pv)))]))
    return out


def keepdecl_sites(t, addr):
    import denamesweep as DN
    out = []
    tl = t.split('\n')
    for c in DN.sites(t, addr, ['before']):
        s, e, rep, lab = c[0], c[1], c[2], c[3]
        if 'all' not in lab:
            continue
        v = t[:s] + rep + t[e:]
        i = t.count('\n', 0, s)
        # the declaration line(s) removed by the rewrite: the first lines of t from i on that v lacks
        vl = v.split('\n')
        if vl[:i] != tl[:i]:
            continue
        j = i
        while j < len(tl) and j < len(vl) and tl[j] == vl[j]:
            j += 1
        k = j
        while k < len(tl) and not tl[k].rstrip().endswith(';'):
            k += 1
        decl = tl[j:k + 1]
        if not decl or '=' not in decl[0]:
            continue
        nv = '\n'.join(vl[:j] + decl + vl[j:])
        if nv == t:
            continue
        a = 0
        n = min(len(t), len(nv))
        while a < n and t[a] == nv[a]:
            a += 1
        b_ = 0
        while b_ < n - a and t[-1 - b_] == nv[-1 - b_]:
            b_ += 1
        out.append(('keepdecl:%s@L%d' % (lab, j + 1), [(a, len(t) - b_, nv[a:len(nv) - b_])]))
    return out


def sites(t, addr, gens=XGENS):
    out = []
    for g in gens:
        if g == 'cw':
            out += [('cw', lab, ed) for lab, ed in cw_sites(t, addr)]
        elif g == 'acc':
            out += [('acc', lab, ed) for lab, ed in acc_sites(t, addr)]
        elif g == 'opswap':
            out += [('opswap', lab, ed) for lab, ed in opswap_sites(t, addr)]
        elif g == 'keepdecl':
            out += [('keepdecl', lab, ed) for lab, ed in keepdecl_sites(t, addr)]
        elif g == 'swrap':
            out += [('swrap', lab, ed) for lab, ed in swrap_sites(t, addr)]
        elif g == 'incf':
            out += [('incf', lab, ed) for lab, ed in incf_sites(t, addr)]
    return out


def main():
    import argparse
    import fe
    ap = argparse.ArgumentParser()
    ap.add_argument('--sites', nargs=2, required=True)
    ap.add_argument('--gens', default=','.join(XGENS))
    a = ap.parse_args()
    unit = a.sites[0] if a.sites[0].startswith(('game/', 'libs/')) else 'game/' + a.sites[0]
    t = probe(open(fe.R + '/' + unit, encoding='latin-1').read())
    cs = sites(t, int(a.sites[1], 16), a.gens.split(','))
    for g, lab, ed in cs:
        s, e, r = ed[0]
        print('%-7s %-28s %s  ->  %s' % (g, lab, ' '.join(t[s:e].split())[:60], ' '.join(r.split())[:60]))
    print(len(cs), 'sites')


if __name__ == '__main__':
    main()
