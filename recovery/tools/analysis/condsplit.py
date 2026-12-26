#!/usr/bin/env python3
"""condsplit.py: split/merge short-circuit conditions (round 53; propose_pact 392 -> 237, MATCHING_GUIDE 4.0zl).

  condsplit.py --sites <unit> <addr>                 list the sites of one function (no compile)
  condsplit.py --fn <unit> <addr> [--show N]         sweep one function and print the ranked variants
  condsplit.py LIST OUTDIR [--skip A,..]             sweep every `unit addr` line of LIST (resumable, OUTDIR/log.jsonl)
  condsplit.py --from FEALL.json OUTDIR [--skip ..]  same, over the non-exact, unclaimed functions of a feall --all pass

VC6 does not lower `if (A && B) S` and `if (A) { if (B) S }` identically: the nested form ends a block after the
inner test, which changes which loaded values the optimiser reuses in S and which variables stay in memory
(propose_pact: the nested form CSEs the compare's load into the body and keeps partner_id in its slot, as the
image does). The variants keep evaluation order and short-circuiting exactly:

  A<k>  `if (A1 && .. && An) S`  -> `if (A1 && .. Ak) { if (Ak+1 && .. An) S }`        (k = 1..n-1)
        with an else: `if (..Ak) { if (Ak+1..) S else E } else E` when E is tiny (CS_TINY chars, no label/case)
  M     `if (A) { if (B) S }` (the outer body is that one else-less if, the outer has no else) -> `if (A && B) S`
  O<k>  `if (A1 || .. || An) S [else E]` -> `if (A1..Ak) S else if (Ak+1..An) S [else E]` when S is tiny
  W<k>  `while (A1 && .. An) S` / `for (I; A1 && .. An; N) S` -> `while (A1..Ak) { if (!(Ak+1..An)) break; S }`
        (`continue` still re-tests A then the guard, after N in a for)
  R     `while (A) { if (C) break; ..}` / `for (I; A; N) { if (C) break; ..}` -> `while (A && !(C)) { ..}`
        (`while (1)`, `for (;;)`: the condition becomes `!(C)`)

Conditions with a top-level `?:`, comma or assignment are skipped (an assignment binds looser than `&&`), as are
sites whose condition holds a `//` comment or a preprocessor line. Edits are small point edits, so nested sites
compose in pairs. Per function: every site alone, then pairs among the CS_TOP (12) best moved sites that do not hurt
structure (CS_MAX2 150). Key and ranking are cmpflip.py's (EH, named calls, |frame - image|, jcc/jmp/call/ret count
distance, hunks, rows). The nested forms open a block scope, which moves the front-end symbol counter ($SG numbers):
after applying, run `recover rebind-literals --unit <unit> --write`. Screen only: read the site in fe.py --all (the
image must reuse/reload where the variant does) before applying by hand; confirm with recover measure.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1."""
import sys, os, re, json
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, fnsweep, cmpflip as CF
from rules import mask, match, skipws

R = fe.R
MAX2 = int(os.environ.get('CS_MAX2', '150'))
TOP = int(os.environ.get('CS_TOP', '12'))
TINY = int(os.environ.get('CS_TINY', '160'))
WORD = re.compile(r'[A-Za-z_]\w*')
ASSIGN = CF.ASSIGN


def word(mt, i):
    m = WORD.match(mt, i)
    if not m or (i and (mt[i - 1].isalnum() or mt[i - 1] == '_')): return ''
    return m.group(0)


def stmt_end(mt, i, hi):
    """index just past the statement starting at (or after whitespace from) i, or None"""
    i = skipws(mt, i)
    if i >= hi: return None
    c = mt[i]
    if c == '{':
        j = match(mt, i, '{', '}')
        return j + 1 if 0 <= j < hi else None
    if c == ';': return i + 1
    w = word(mt, i)
    if w in ('if', 'while', 'for', 'switch'):
        p = skipws(mt, i + len(w))
        if mt[p] != '(': return None
        q = match(mt, p, '(', ')')
        if q < 0 or q >= hi: return None
        e = stmt_end(mt, q + 1, hi)
        if e is None: return None
        if w == 'if':
            k = skipws(mt, e)
            if word(mt, k) == 'else': e = stmt_end(mt, k + 4, hi)
        return e
    if w == 'do':
        e = stmt_end(mt, i + 2, hi)
        if e is None: return None
        k = skipws(mt, e)
        if word(mt, k) != 'while': return None
        p = skipws(mt, k + 5); q = match(mt, p, '(', ')')
        if q < 0: return None
        s = skipws(mt, q + 1)
        return s + 1 if mt[s] == ';' else None
    if w in ('else', 'case', 'default'): return None
    if w:
        k = skipws(mt, i + len(w))
        if mt[k] == ':' and mt[k + 1] != ':': return None   # labelled statement: skip
    d = 0; j = i
    while j < hi:
        c = mt[j]
        if c in '([{': d += 1
        elif c in ')]}':
            d -= 1
            if d < 0: return None
        elif c == ';' and d == 0: return j + 1
        j += 1
    return None


def split_cond(mt, a, b):
    """(op, [(s, e), ...], [(op_s, op_e), ...]) for the top-level && or || of mt[a:b], or None"""
    tk = CF.tokens(mt, a, b); d = 0; ands = []; ors = []
    for k, (p, q, s) in enumerate(tk):
        if s in '([': d += 1
        elif s in ')]': d -= 1
        elif d == 0:
            if s in ('?', ',', '#') or s in ASSIGN: return None
            if s == '&&': ands.append((p, q))
            elif s == '||': ors.append((p, q))
    ops = ors or ands
    if not ops: return ('', [(a, b)], [])
    op = '||' if ors else '&&'
    parts = []; s0 = a
    for p, q in ops:
        parts.append((s0, p)); s0 = q
    parts.append((s0, b))
    parts = [(skipws(mt, s), e - (len(mt[s:e]) - len(mt[s:e].rstrip()))) for s, e in parts]
    return op, parts, ops


def needs_wrap(mt, a, b):
    """mt[a:b] needs parentheses as an && operand"""
    sc = split_cond(mt, a, b)
    return sc is None or sc[0] == '||'


def tiny(t, mt, s, e):
    if e - s > TINY: return False
    seg = mt[s:e]
    if re.search(r'\bcase\b|\bdefault\b|^\s*[A-Za-z_]\w*\s*:(?!:)', seg, re.M): return False
    if '#' in seg: return False
    return True


def neg(t):
    t = ' '.join(t.split())
    return '!(%s)' % t


def sites(t, addr):
    """[(edits, label)] with edits = [(start, end, text)] point edits for the function at addr"""
    lo, hi, _, _ = fnsweep.span(t, addr)
    mt = mask(t)
    b0 = mt.find('{', mt.find('\n', lo))
    if b0 < 0 or b0 > hi: return []
    body = re.sub(r'(?m)^[ \t]*#.*$', lambda m: '#' * len(m.group(0)), mt[b0:hi])
    mt = mt[:b0] + body + mt[hi:]
    out = []
    line = lambda p: t.count('\n', 0, p) + 1
    clean = lambda s, e: '//' not in t[s:e] and '/*' not in t[s:e] and '#' not in mt[s:e]
    for m in re.finditer(r'\b(if|while|for)\s*\(', mt[b0:hi]):
        kw = m.group(1); i = b0 + m.start()
        if word(mt, i) != kw: continue
        p = b0 + m.end() - 1; q = match(mt, p, '(', ')')
        if q < 0 or q >= hi: continue
        L = line(i)
        bs = skipws(mt, q + 1); be = stmt_end(mt, bs, hi)
        if be is None: continue
        if kw == 'for':
            tk = CF.tokens(mt, p + 1, q); d = 0; semi = []
            for (x, y, s) in tk:
                if s in '([': d += 1
                elif s in ')]': d -= 1
                elif s == ';' and d == 0: semi.append(x)
            if len(semi) != 2: continue
            ca, cb = semi[0] + 1, semi[1]
        else:
            ca, cb = p + 1, q
        if not clean(ca, cb): continue
        sc = split_cond(mt, ca, cb)
        if sc is None: continue
        op, parts, ops = sc
        if kw == 'if':
            k = skipws(mt, be); has_else = word(mt, k) == 'else'
            es = ee = None
            if has_else:
                es = skipws(mt, k + 4); ee = stmt_end(mt, es, hi)
                if ee is None: continue
            if op == '&&':
                for j in range(len(ops)):
                    ed = [(parts[j][1], parts[j + 1][0], ') { if (')]
                    if not has_else: ed.append((be, be, ' }'))
                    elif tiny(t, mt, es, ee): ed.append((ee, ee, ' } else ' + t[es:ee]))
                    else: continue
                    out.append((ed, 'A%d@%d' % (j + 1, L)))
            elif op == '||' and tiny(t, mt, bs, be):
                for j in range(len(ops)):
                    out.append(([(parts[j][1], parts[j + 1][0], ') ' + t[bs:be] + ' else if (')], 'O%d@%d' % (j + 1, L)))
            # M: merge with a directly nested else-less if
            if not has_else:
                braced = mt[bs] == '{'
                ii = skipws(mt, bs + 1) if braced else bs
                if word(mt, ii) == 'if':
                    p2 = skipws(mt, ii + 2); q2 = match(mt, p2, '(', ')')
                    if mt[p2] == '(' and 0 < q2 < hi:
                        ie = stmt_end(mt, q2 + 1, hi)
                        ie2 = stmt_end(mt, ii, hi)
                        ok = ie is not None and ie == ie2   # no else on the inner if
                        if ok and braced: ok = skipws(mt, ie) == be - 1
                        if ok and clean(p2 + 1, q2) and clean(q, p2) and split_cond(mt, p2 + 1, q2) is not None:
                            wa = op == '||'; wb = needs_wrap(mt, p2 + 1, q2)
                            ed = [(q, p2 + 1, (')' if wa else '') + ' && ' + ('(' if wb else ''))]
                            if wa: ed.append((ca, ca, '('))
                            if wb: ed.append((q2, q2, ')'))
                            if braced: ed.append((be - 1, be, ''))
                            out.append((ed, 'M@%d' % L))
        else:
            # W: loop condition conjunct into a body guard
            if op == '&&' and mt[bs] != ';':
                for j in range(len(ops)):
                    rest = t[parts[j + 1][0]:parts[-1][1]]
                    guard = ' { if (%s) break; ' % neg(rest)
                    if kw == 'while':
                        ed = [(parts[j][1], q + 1, ')' + guard)]
                    else:
                        ed = [(parts[j][1], parts[-1][1], ''), (q + 1, q + 1, guard)]
                    ed.append((be, be, ' }'))
                    out.append((ed, 'W%d@%d' % (j + 1, L)))
            # R: leading `if (C) break;` of a braced body into the condition
            if mt[bs] == '{':
                ii = skipws(mt, bs + 1)
                if word(mt, ii) == 'if':
                    p2 = skipws(mt, ii + 2); q2 = match(mt, p2, '(', ')')
                    if mt[p2] == '(' and 0 < q2 < hi:
                        k2 = skipws(mt, q2 + 1)
                        if mt.startswith('break', k2) and word(mt, k2) == 'break':
                            k3 = skipws(mt, k2 + 5)
                            if mt[k3] == ';' and word(mt, skipws(mt, k3 + 1)) != 'else' and clean(p2 + 1, q2):
                                C = neg(t[p2 + 1:q2]); cur = t[ca:cb].strip()
                                if cur in ('', '1', 'true', 'TRUE'): ed = [(ca, cb, C if kw == 'while' else ' ' + C)]
                                else:
                                    w = op == '||' or needs_wrap(mt, ca, cb)
                                    ed = [(parts[-1][1], parts[-1][1], (')' if w else '') + ' && ' + C)]
                                    if w: ed.append((parts[0][0], parts[0][0], '('))
                                ed.append((ii, k3 + 1, ''))
                                out.append((ed, 'R@%d' % L))
    seen = {}; res = []
    for ed, lab in out:
        seen[lab] = seen.get(lab, 0) + 1
        res.append((ed, lab if seen[lab] == 1 else '%s.%d' % (lab, seen[lab])))
    return res


def compatible(e1, e2):
    for s1, x1, _ in e1:
        for s2, x2, _ in e2:
            if s1 < x2 and s2 < x1: return False           # overlapping replacement ranges
            if s1 == x1 == s2 == x2: continue                # two inserts at one point: fine
            if (s1 == x1 and s2 < s1 < x2) or (s2 == x2 and s1 < s2 < x1): return False
    return True


def apply(t, edits):
    for s, e, rep in sorted(edits, key=lambda c: (-c[0], -c[1])): t = t[:s] + rep + t[e:]
    return t


def sweep_fn(unit, addr, lanes, show=0):
    a = int(addr, 16); t = open(R + '/' + unit, encoding='latin-1').read()
    st = sites(t, a)
    rec = dict(fn=[unit, addr], n1=len(st))
    if not st: return rec
    _, _, ilo, ihi = fnsweep.span(t, a)
    u = unit[4:]
    B = CF.evaluate(u, a, ilo, ihi, t, lanes[0])
    rec['base'] = B
    if B is None: return rec

    def run(deck):
        res = [None] * len(deck)

        def lane(j):
            for i in range(j, len(deck), len(lanes)):
                res[i] = CF.evaluate(u, a, ilo, ihi, deck[i][1], lanes[j])
        with ThreadPoolExecutor(len(lanes)) as ex: list(ex.map(lane, range(len(lanes))))
        return res
    d1 = [(lab, apply(t, ed)) for ed, lab in st]
    r1 = run(d1)
    moved = [i for i in range(len(st)) if r1[i] is not None and r1[i] != B]
    moved.sort(key=lambda i: (not CF.better(r1[i], B), r1[i]))
    moved = [i for i in moved if not CF.worse_struct(r1[i], B)][:TOP]
    idx2 = [(moved[x], moved[y]) for x in range(len(moved)) for y in range(x + 1, len(moved))
            if compatible(st[moved[x]][0], st[moved[y]][0])]
    idx2.sort(key=lambda p: (r1[p[0]], r1[p[1]]))
    idx2 = idx2[:MAX2]
    d2 = [(st[i][1] + '+' + st[j][1], apply(t, st[i][0] + st[j][0])) for i, j in idx2]
    r2 = run(d2) if d2 else []
    deck = d1 + d2; res = r1 + r2
    rec['n2'] = len(d2); rec['moved'] = len(moved)
    rec['fail'] = [deck[i][0] for i, r in enumerate(res) if r is None]
    rec['wins'] = sorted([(deck[i][0], res[i]) for i in range(len(deck)) if CF.better(res[i], B)], key=lambda kv: kv[1])[:20]
    rec['exact'] = [deck[i][0] for i, r in enumerate(res) if r and r[5] == 0]
    best = None
    for i, r in enumerate(res):
        if CF.better(r, B) and (best is None or CF.better(r, res[best])): best = i
    if best is not None:
        rec['best'] = deck[best][0]; rec['key'] = res[best]; rec['text'] = deck[best][1]
    if show:
        order = sorted(range(len(deck)), key=lambda i: (res[i] is None, res[i] or ()))
        print('base', B, 'sites', len(st), 'moved', len(moved), 'pairs', len(d2))
        for i in order[:show]: print('  ', res[i], deck[i][0])
    return rec


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    norm = lambda u: u if u.startswith(('game/', 'libs/')) else 'game/' + u
    if '--sites' in a:
        i = a.index('--sites'); unit, addr = norm(a[i + 1]), a[i + 2]
        t = open(R + '/' + unit, encoding='latin-1').read()
        for ed, lab in sites(t, int(addr, 16)):
            lo = min(e[0] for e in ed); hi = max(e[1] for e in ed)
            new = apply(t, ed)
            print('%-10s %s' % (lab, ' '.join(new[lo:hi + (len(new) - len(t))].split())[:160]))
        return
    lanes = CF.lanes_env()
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = norm(a[i + 1]), a[i + 2]
        rec = sweep_fn(unit, addr, lanes, show=int(opt('--show', '12')))
        print('best', rec.get('best'), rec.get('key'), 'exact', rec.get('exact'), 'fail', rec.get('fail'))
        if '--write' in a and rec.get('text'): open(R + '/' + unit, 'w', encoding='latin-1').write(rec['text'])
        return
    skip = set(x.upper().replace('0X', '') for x in (opt('--skip', '') or '').split(',') if x)
    if '--from' in a:
        outd = a[a.index('--from') + 2]
        work = [(x['unit'], x['addr']) for x in json.load(open(opt('--from')))
                if not x['exact'] and x['diff'] > 0 and not x.get('claimed')]
    else:
        outd = a[1]; work = [tuple(l.split()[:2]) for l in open(a[0]) if l.strip()]
    os.makedirs(outd, exist_ok=True)
    logp = outd + '/log.jsonl'; done = set()
    if os.path.exists(logp):
        for l in open(logp): done.add(tuple(json.loads(l)['fn']))
    fe.compile_cmd(work[0][0])
    for unit, addr in work:
        if (unit, addr) in done or addr.upper().replace('0X', '') in skip: continue
        try:
            rec = sweep_fn(unit, addr, lanes)
        except Exception as e:
            rec = dict(fn=[unit, addr], error=repr(e)[:200])
        text = rec.pop('text', None)
        if text:
            open('%s/%s_%s.cpp' % (outd, addr, re.sub(r'[^\w+]', '_', rec['best'])), 'w', encoding='latin-1').write(text)
        print(unit, addr, rec.get('n1'), rec.get('n2'), rec.get('base'), '->', rec.get('key'), rec.get('best'),
              'EXACT' if rec.get('exact') else '', flush=True)
        open(logp, 'a').write(json.dumps(rec) + '\n')


if __name__ == '__main__':
    main()
