#!/usr/bin/env python3
"""callwrap.py: does an inline expansion at a CALL decide an ordering tie? (MATCHING_GUIDE 4.0zi, the call-side
twin of accobj.py, which probes member reads.)

  callwrap.py --sites <unit> <addr> [--kinds R,A,C,H,X]   list the probe sites of one function
  callwrap.py --fn <unit> <addr> [--show N] [--kinds ..]   sweep one function and print the ranked variants
  callwrap.py --from FEALL.json OUTDIR [--skip A,..] [--max N] [--kinds ..]   every non-exact, unclaimed function
                                                           of a feall --all pass (resumable, OUTDIR/log.jsonl)

Site kinds, each applied alone (then pairs of the CW_TOP best non-hurting sites, at most CW_MAX2):
  R  call result through an identity inline:   f(x)          -> cw_id(f(x))
  A  one call argument through it:             f(a, b + 1)   -> f(a, cw_id(b + 1))  (arguments with an operator;
                                               CW_ARGALL=1 adds plain names and member reads, accobj's domain)
  C  a comparison holding a call as a helper:  f(a) < g(b)   -> cw_lt(f(a), g(b))   (the helper compares its values)
  H  the calls themselves moved into a helper: f(a) < g(b)   -> cw_hx(a, b)  with
                                               `template <..> inline int cw_hx(A0 p0, B0 q0) { return f(p0) < g(q0); }`
  E  a parenthesised arithmetic subexpression cut into its own tree: (a * b) / 56 -> cw_id(a * b) / 56
  X  the comparison mirrored (changes CALL ORDER: only side-effect-free calls; check the image's call order)
The identity probes and the cw_* comparison templates are declared in the base too (after the last #include), so
the front-end symbol counter does not move; an H site replaces the base's unused `cw_hx` placeholder template.
Ranking, `best` and the regswap rule are cmpflip.py's (EH, named calls, frame distance, counts, hunks, rows).
A WIN says where an inline expansion in the original may sit: find the real helper (header inline, Mac traceback,
an existing .cpp static) before landing anything, or land it as `// WORKAROUND(inline): <evidence>`; never
commit a cw_* probe. Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1."""
import sys, os, re, json, collections
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, fnsweep, cmpflip as CF
from rules import mask

R = fe.R
TOP = int(os.environ.get('CW_TOP', '8'))
MAX2 = int(os.environ.get('CW_MAX2', '40'))
MAXSITES = int(os.environ.get('CW_MAXSITES', '100'))
OPS = {'<': 'lt', '>': 'gt', '<=': 'le', '>=': 'ge', '==': 'eq', '!=': 'ne'}
PROBE = ('template <class T> inline T cw_id(T v) { return v; }\n'
         + ''.join('template <class A, class B> inline int cw_%s(A a, B b) { return a %s b; }\n' % (n, o)
                   for o, n in OPS.items())
         + 'template <class A, class B> inline int cw_hx(A a, B b) { return 0; }')
PLACEHOLDER = 'template <class A, class B> inline int cw_hx(A a, B b) { return 0; }'
NOTCALL = {'sizeof', 'if', 'while', 'for', 'switch', 'return', 'int', 'char', 'short', 'long', 'unsigned', 'signed',
           'float', 'double', 'void', 'bool', 'catch', 'defined', '__asm', 'operator', 'static_cast', 'reinterpret_cast',
           'const_cast', 'dynamic_cast', 'new', 'delete', 'throw', 'case', 'else', 'do', 'goto', 'BYTE', 'WORD', 'DWORD'}
BINOP = {'+', '-', '*', '/', '%', '<<', '>>', '&', '|', '^'}
CW_ARGALL = os.environ.get('CW_ARGALL', '0')
STMT_START = {';', '{', '}', 'else', ':', ')'}
LIT = re.compile(r"^(-?\s*(0x[0-9A-Fa-f]+|\d+(\.\d*)?[fFuUlL]*)|'.*'|\".*\"|NULL|true|false|nullptr)$")


def insert_probe(t):
    L = t.split('\n')
    inc = max([i for i, l in enumerate(L[:400]) if l.startswith('#include')] or [0])
    L.insert(inc + 1, PROBE)
    return '\n'.join(L)


def body_tokens(t, addr):
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = mask(t)
    b = mt.find('{', mt.find('\n', lo))
    if b < 0 or b > hi: return None, None
    body = re.sub(r'(?m)^[ \t]*#.*$', lambda m: ' ' * len(m.group(0)), mt[b:hi])
    mt = mt[:b] + body + mt[hi:]
    return CF.tokens(mt, b, hi), mt


def match_close(tk, k):
    """index of the token closing the bracket at tk[k]"""
    o = tk[k][2]; c = {'(': ')', '[': ']', '{': '}'}[o]; d = 0
    for i in range(k, len(tk)):
        if tk[i][2] == o: d += 1
        elif tk[i][2] == c:
            d -= 1
            if d == 0: return i
    return None


def match_open(tk, k):
    c = tk[k][2]; o = {')': '(', ']': '['}[c]; d = 0
    for i in range(k, -1, -1):
        if tk[i][2] == c: d += 1
        elif tk[i][2] == o:
            d -= 1
            if d == 0: return i
    return None


def postfix_start(tk, k):
    """first token of the postfix expression whose call name is tk[k] (walks back over `.`, `->`, `::`)"""
    i = k
    while i >= 2 and tk[i - 1][2] in ('.', '->', '::'):
        j = i - 2; s = tk[j][2]
        if s in (')', ']'):
            j = match_open(tk, j)
            if j is None: return None
            if j and re.match(r'[A-Za-z_]\w*$', tk[j - 1][2]) and tk[j - 1][2] not in NOTCALL: j -= 1
        elif not re.match(r'[A-Za-z_]\w*$', s): return None
        i = j
    return i


def calls(tk):
    """[(start token, name token, open, close)] of every call expression in the body"""
    out = []
    for k in range(1, len(tk) - 1):
        s = tk[k][2]
        if not re.match(r'[A-Za-z_]\w*$', s) or s in NOTCALL or tk[k + 1][2] != '(': continue
        if tk[k - 1][2] in ('~',) or s.startswith('__'): continue
        c = match_close(tk, k + 1)
        if c is None: continue
        st = postfix_start(tk, k)
        if st is None: continue
        out.append((st, k, k + 1, c))
    return out


def args(tk, o, c):
    """token ranges of the top-level arguments between tk[o] '(' and tk[c] ')'"""
    out = []; d = 0; a = o + 1
    for i in range(o + 1, c):
        s = tk[i][2]
        if s in '([{': d += 1
        elif s in ')]}': d -= 1
        elif s == ',' and d == 0: out.append((a, i - 1)); a = i + 1
    if a <= c - 1: out.append((a, c - 1))
    return out


def operand(tk, k, step):
    """cmpflip.operand that admits calls: token range of the comparison operand next to tk[k]"""
    d = 0; i = k + step; last = None
    while 0 <= i < len(tk):
        s = tk[i][2]
        if s in '([':
            if step < 0:
                if d == 0: break
                d -= 1
            else: d += 1
        elif s in ')]':
            if step > 0:
                if d == 0: break
                d -= 1
            else: d += 1
        elif d == 0:
            if s in CF.STOP or s in CF.KW_STOP: break
            if s in CF.CMP: return None
            if s == '&':
                if step > 0:
                    if last is not None: break
                else:
                    prev = tk[i - 1][2] if i else ';'
                    if CF.ENDS.search(prev) and prev not in CF.KW_STOP: break
            if s == '#': return None
        last = i; i += step
    if last is None or d: return None
    a, b = (last, k - 1) if step < 0 else (k + 1, last)
    for x in tk[a:b + 1]:
        if x[2] in ('++', '--', 'operator', 'template') or x[2] in CF.ASSIGN: return None
    return a, b


def one_line(t, s, e): return ' '.join(t[s:e].split())


def sites(t, addr, kinds='ERACHX'):
    """[(start, end, replacement, label, helper-or-None)]"""
    tk, mt = body_tokens(t, addr)
    if not tk: return []
    out = []
    line = lambda p: t.count('\n', 0, p) + 1
    cl = calls(tk)
    for st, nm, o, c in cl:
        s, e = tk[st][0], tk[c][1]
        txt = t[s:e]
        if '//' in txt or '/*' in txt: continue
        prev = tk[st - 1][2]; nxt = tk[c + 1][2] if c + 1 < len(tk) else ';'
        stmt = prev in STMT_START and nxt == ';' and not (prev == ')' and tk[st - 1][0] >= 0 and False)
        if prev == ')':
            # `if (x) f();` statement vs `(T)f()` cast: a cast's ')' follows a type name
            stmt = nxt == ';' and tk[match_open(tk, st - 1) - 1][2] in ('if', 'while', 'for')
        if 'R' in kinds and not stmt and nxt not in CF.ASSIGN and nxt not in ('++', '--') \
                and not (prev == '&' and not CF.ENDS.search(tk[st - 2][2] if st >= 2 else ';')):
            out.append((s, e, 'cw_id(%s)' % one_line(t, s, e), 'R:%s@%d' % (tk[nm][2], line(s)), None))
        if 'A' in kinds:
            for a, b in args(tk, o, c):
                at = one_line(t, tk[a][0], tk[b][1])
                if LIT.match(at) or '//' in at or '/*' in at: continue
                # plain names and member reads are accobj.py's; an argument site is an expression with an operator
                if CW_ARGALL == '0' and not any(x[2] in BINOP for x in tk[a:b + 1]): continue
                out.append((tk[a][0], tk[b][1], 'cw_id(%s)' % at, 'A:%s.%d@%d' % (tk[nm][2], args(tk, o, c).index((a, b)),
                                                                                   line(tk[a][0])), None))
    if 'E' in kinds:
        # a parenthesised arithmetic subexpression (not a call's argument list, a condition or a cast) cut into
        # its own expression tree by an inline level: `(a * b) / 56` -> `cw_id(a * b) / 56`
        for k, (p, q, s) in enumerate(tk):
            if s != '(' or k == 0: continue
            pv = tk[k - 1][2]
            if re.match(r'\w', pv) or pv in (')', ']'): continue
            if pv == '>' and any(x[2].endswith('_cast') for x in tk[max(0, k - 5):k]): continue   # static_cast<T>(..)
            c = match_close(tk, k)
            if c is None or c == k + 1: continue
            inner = tk[k + 1:c]
            d = 0; top = False
            for x in inner:
                if x[2] in '([': d += 1
                elif x[2] in ')]': d -= 1
                elif d == 0 and x[2] in BINOP: top = True
                elif d == 0 and (x[2] in CF.ASSIGN or x[2] in ('++', '--', ',', '?')): top = None; break
            if not top or inner[-1][2] == '*': continue
            nx = tk[c + 1][2] if c + 1 < len(tk) else ';'
            if re.match(r'[\w(]', nx): continue   # a cast
            et = one_line(t, tk[k][0], tk[c][1])
            if '//' in et or '/*' in et: continue
            out.append((tk[k][0], tk[c][1], 'cw_id%s' % et, 'E@%d' % line(p), None))
    callset = {nm for _, nm, _, _ in cl}
    for k, (p, q, s) in enumerate(tk):
        if s not in CF.CMP or (k and tk[k - 1][2] == 'operator'): continue
        L = operand(tk, k, -1); Rr = operand(tk, k, 1)
        if not L or not Rr: continue
        hasL = any(L[0] <= x <= L[1] for x in callset); hasR = any(Rr[0] <= x <= Rr[1] for x in callset)
        if not (hasL or hasR): continue
        ls, le = tk[L[0]][0], tk[L[1]][1]; rs, re_ = tk[Rr[0]][0], tk[Rr[1]][1]
        if '//' in t[ls:re_] or '/*' in t[ls:re_]: continue
        lt, rt = one_line(t, ls, le), one_line(t, rs, re_)
        ln = line(p)
        if 'C' in kinds:
            out.append((ls, re_, 'cw_%s(%s, %s)' % (OPS[s], lt, rt), 'C@%d' % ln, None))
        if 'X' in kinds and hasL and hasR:
            out.append((ls, re_, '%s %s %s' % (rt, CF.CMP[s], lt), 'X@%d' % ln, None))
        if 'H' in kinds:
            # each side that is exactly one call `name(args)` passes its arguments; any other side passes its value
            params = []; argv = []; body = []
            for (a, b) in (L, Rr):
                full = [c_ for c_ in cl if c_[0] == a and c_[3] == b]
                if full:
                    st_, nm_, o_, c_ = full[0]
                    al = args(tk, o_, c_); ps = []
                    for (x, y) in al:
                        n = 'p%d' % len(params); params.append(n); argv.append(one_line(t, tk[x][0], tk[y][1])); ps.append(n)
                    body.append('%s(%s)' % (one_line(t, tk[st_][0], tk[nm_][1]), ', '.join(ps)))
                else:
                    n = 'p%d' % len(params); params.append(n); argv.append(one_line(t, tk[a][0], tk[b][1])); body.append(n)
            if body[0].startswith('p') and body[1].startswith('p'): continue
            if any(re.search(r'\bthis\b|->|\.', b_.split('(')[0]) for b_ in body if not b_.startswith('p')): continue
            helper = 'template <%s> inline int cw_hx(%s) { return %s %s %s; }' % (
                ', '.join('class T%d' % i for i in range(len(params))),
                ', '.join('T%d %s' % (i, n) for i, n in enumerate(params)), body[0], s, body[1])
            out.append((ls, re_, 'cw_hx(%s)' % ', '.join(argv), 'H@%d' % ln, helper))
    # argument probes last: when MAXSITES cuts a giant, the result/comparison sites stay
    out.sort(key=lambda x: 'ECHXAR'.index(x[3][0]))
    seen = collections.Counter(); res = []
    for s_, e_, r_, l_, h_ in out:
        seen[l_] += 1
        res.append((s_, e_, r_, l_ if seen[l_] == 1 else '%s.%d' % (l_, seen[l_]), h_))
    return res[:MAXSITES]


def apply(t, chosen):
    hs = [c[4] for c in chosen if c[4]]
    if len(hs) > 1: return None
    for s, e, rep, _, _ in sorted(chosen, key=lambda c: -c[0]): t = t[:s] + rep + t[e:]
    if hs: t = t.replace(PLACEHOLDER, hs[0], 1)
    return t


def sweep_fn(unit, addr, lanes, show=0, kinds='ERACHX'):
    a = int(addr, 16)
    t = insert_probe(open(R + '/' + unit, encoding='latin-1').read())
    st = sites(t, a, kinds)
    rec = dict(fn=[unit, addr], n1=len(st))
    if not st: return rec
    _, _, ilo, ihi = fnsweep.span(t, a)
    u = unit[4:]
    B = CF.evaluate(u, a, ilo, ihi, t, lanes[0])
    rec['base'] = B
    if B is None: return rec
    Bd = CF.OFFS[B + (lanes[0], hash(t))]
    img_rows = [o[0] for o in fe.imgdis(ilo, ihi)]

    def run(deck):
        res = [None] * len(deck)

        def lane(j):
            for i in range(j, len(deck), len(lanes)):
                if deck[i][1] is None: continue
                res[i] = CF.evaluate(u, a, ilo, ihi, deck[i][1], lanes[j])
                if res[i] is not None and res[i][:5] == B[:5] and res[i][5] < B[5] \
                        and CF.regswap(Bd, CF.OFFS[res[i] + (lanes[j], hash(deck[i][1]))], img_rows):
                    res[i] = res[i] + ('regswap',)
        with ThreadPoolExecutor(len(lanes)) as ex: list(ex.map(lane, range(len(lanes))))
        return res
    d1 = [(c[3], apply(t, [c])) for c in st]
    r1 = run(d1)
    moved = [i for i in range(len(st)) if r1[i] is not None and r1[i] != B]
    rec['ident'] = sum(1 for r in r1 if r == B); rec['err'] = sum(1 for r in r1 if r is None)
    moved.sort(key=lambda i: (not CF.better(r1[i], B), r1[i]))
    moved = [i for i in moved if not CF.worse_struct(r1[i], B)][:TOP]
    idx2 = []
    for x in range(len(moved)):
        for y in range(x + 1, len(moved)):
            ci, cj = st[moved[x]], st[moved[y]]
            if ci[1] > cj[0] and cj[1] > ci[0]: continue
            if ci[4] and cj[4]: continue
            idx2.append((moved[x], moved[y]))
    idx2.sort(key=lambda p: (r1[p[0]], r1[p[1]]))
    idx2 = idx2[:MAX2]
    d2 = [(st[i][3] + '+' + st[j][3], apply(t, [st[i], st[j]])) for i, j in idx2]
    r2 = run(d2) if d2 else []
    deck = d1 + d2; res = r1 + r2
    rec['n2'] = len(d2); rec['moved'] = len(moved)
    rec['wins'] = sorted([(deck[i][0], res[i]) for i in range(len(deck)) if CF.better(res[i], B)], key=lambda kv: kv[1])[:20]
    rec['exact'] = [deck[i][0] for i, r in enumerate(res) if r and r[5] == 0]
    rec['regswap'] = [deck[i][0] for i, r in enumerate(res) if r and r[-1] == 'regswap']
    best = None
    for i, r in enumerate(res):
        if CF.better(r, B) and (best is None or CF.better(r, res[best])): best = i
    if best is not None:
        rec['best'] = deck[best][0]; rec['key'] = res[best]; rec['text'] = deck[best][1]
        lab = set(rec['best'].split('+'))
        rec['best_sites'] = [(c[3], t[c[0]:c[1]], c[2], c[4]) for c in st if c[3] in lab]
    if show:
        order = sorted(range(len(deck)), key=lambda i: (res[i] is None, res[i] or ()))
        print('base', B, 'sites', len(st), 'moved', len(moved), 'pairs', len(d2), 'identical', rec['ident'], 'err', rec['err'])
        for i in order[:show]: print('  ', res[i], deck[i][0])
    return rec


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    kinds = opt('--kinds', 'E,R,A,C,H,X').replace(',', '')
    if '--sites' in a:
        i = a.index('--sites'); unit, addr = a[i + 1], a[i + 2]
        unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
        t = insert_probe(open(R + '/' + unit, encoding='latin-1').read())
        for s, e, rep, lab, h in sites(t, int(addr, 16), kinds):
            print('%-16s %-50s -> %s%s' % (lab, ' '.join(t[s:e].split())[:50], rep[:90], ('   [' + h + ']') if h else ''))
        return
    lanes = CF.lanes_env()
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = a[i + 1], a[i + 2]
        unit = unit if unit.startswith(('game/', 'libs/')) else 'game/' + unit
        rec = sweep_fn(unit, addr, lanes, show=int(opt('--show', '12')), kinds=kinds)
        print('best', rec.get('best'), rec.get('key'), 'exact', rec.get('exact'))
        for x in rec.get('best_sites', []): print('  ', x)
        return
    skip = set(x.upper().replace('0X', '') for x in (opt('--skip', '') or '').split(',') if x)
    outd = a[a.index('--from') + 2]
    rows = [x for x in json.load(open(opt('--from'))) if not x['exact'] and (x.get('diff') or 0) > 0 and not x.get('claimed')]
    rows.sort(key=lambda x: x['diff'])
    work = [(x['unit'], x['addr']) for x in rows[:int(opt('--max', '300'))]]
    os.makedirs(outd, exist_ok=True)
    logp = outd + '/log.jsonl'; done = set()
    if os.path.exists(logp):
        for l in open(logp): done.add(tuple(json.loads(l)['fn']))
    fe.compile_cmd(work[0][0])
    for unit, addr in work:
        if (unit, addr) in done or addr.upper().replace('0X', '') in skip: continue
        try:
            rec = sweep_fn(unit, addr, lanes, kinds=kinds)
        except Exception as e:
            rec = dict(fn=[unit, addr], error=repr(e)[:200])
        text = rec.pop('text', None)
        if text:
            open('%s/%s_%s.cpp' % (outd, addr, re.sub(r'[^\w+]', '_', rec['best'])[:60]), 'w', encoding='latin-1').write(text)
        print(unit, addr, rec.get('n1'), rec.get('n2'), rec.get('base'), '->', rec.get('key'), rec.get('best'),
              'EXACT' if rec.get('exact') else '', flush=True)
        open(logp, 'a').write(json.dumps(rec) + '\n')


if __name__ == '__main__':
    main()
