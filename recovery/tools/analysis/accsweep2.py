"""accsweep2.py FEALL.json [--units u1,u2] [--addr A,..] [--list] [--json OUT] [--pairs K] [--no-reverse]

Header-accessor sweep over the non-exact functions of a feall pass (successor of accsweep.py / raccsweep.py).
Accessors are parsed from every src/ header: getters `T name() [const] { return EXPR; }` (EXPR a member chain
such as `count_` or `list_.num()`), predicates `bool name() { return EXPR != 0; }` and setters
`void name(T v) { field = v; }`, in class bodies and `inline T Class::name()` definitions; virtual ones are
skipped. Per function (its ORIGINAL span) the variants are:
  S  one site: a raw read -> getter, raw `x.field = E;` statement -> `x.name(E);`, and (unless --no-reverse)
     the reverse of both;
  A  every site of one (direction, accessor) at once, when it has two or more;
  P  pairs of the best single sites (key no worse than the base), up to --pairs K singles (default 14, 91 pairs).
Each variant is keyed by sdeck (EH distance, named call distance, jcc/jmp/call/ret count distance, control-flow
hunks, rows); WIN = key below the base key. Screens only: semantics are not checked (an accessor of another
class with the same names compiles to something else), read every kept site against the image.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1."""
import sys, os, re, json, argparse, queue, itertools
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, sdeck


def rk(k):
    # the named-call rung reads unreliably when callees.py runs in several threads at once: rank without it
    return (k[0],) + tuple(k[2:5])

GET = re.compile(r'(?<![\w~])(virtual\s+)?(?:static\s+)?(?:inline\s+)?[\w:<>\*& ]*?\b([a-z_]\w*)\s*\(\s*\)\s*(?:const\s*)?'
                 r'\{\s*return\s+(&?(?:this->)?[A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*(?:\(\)|\[\d+\])?)\s*(!=\s*0\s*)?;\s*\}')
SET = re.compile(r'(?<![\w~])(virtual\s+)?(?:inline\s+)?void\s+([a-z_]\w*)\s*\(\s*[\w:<>\*& ]+?[\s\*&](\w+)\s*\)\s*'
                 r'\{\s*(?:this->)?([A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*)\s*=\s*\3\s*;\s*\}')
SETK = re.compile(r'(?<![\w~])(virtual\s+)?(?:inline\s+)?void\s+([a-z_]\w*)\s*\(\s*\)\s*'
                  r'\{\s*(?:this->)?([A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*)\s*=\s*(-?(?:0x[0-9A-Fa-f]+|\d+))\s*;\s*\}')
OUT = re.compile(r'inline\s+[\w:<>\*& ]+?\b(\w+)(?:<[^>]*>)?::([a-z_]\w*)\s*\(\s*\)\s*(?:const\s*)?'
                 r'\{\s*return\s+(?:this->)?([A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*(?:\(\))?)\s*(!=\s*0\s*)?;\s*\}')


def class_spans(t):
    out = []
    for m in re.finditer(r'\b(?:class|struct)\s+([A-Za-z_]\w*)\s*(?::[^{;]*)?\{', t):
        i = m.end(); dep = 1
        while dep and i < len(t):
            c = t[i]; dep += (c == '{') - (c == '}'); i += 1
        out.append((m.start(), i, m.group(1)))
    return out


def accessors():
    acc = []  # dict(kind, cls, name, expr, pred, where)
    for root, _, fs in os.walk(R + '/src'):
        for f in fs:
            if not f.endswith(('.h', '.hpp')):
                continue
            p = os.path.join(root, f); t = open(p, encoding='latin-1').read()
            spans = class_spans(t)

            def cls_at(pos):
                best = None
                for a, b, n in spans:
                    if a <= pos < b and (best is None or a > best[0]):
                        best = (a, n)
                return best and best[1]
            where = os.path.relpath(p, R)
            for m in GET.finditer(t):
                if m.group(1) or m.group(2) in ('return', 'if', 'while', 'operator'):
                    continue
                c = cls_at(m.start())
                if c:
                    acc.append(dict(kind='get', cls=c, name=m.group(2), expr=m.group(3), pred=bool(m.group(4)), where=where))
            for m in SET.finditer(t):
                if m.group(1):
                    continue
                c = cls_at(m.start())
                if c:
                    acc.append(dict(kind='set', cls=c, name=m.group(2), expr=m.group(4), pred=False, where=where))
            for m in SETK.finditer(t):
                c = cls_at(m.start())
                if c and not m.group(1):
                    acc.append(dict(kind='setk', cls=c, name=m.group(2), expr=m.group(3), pred=False, val=m.group(4), where=where))
            for m in OUT.finditer(t):
                acc.append(dict(kind='get', cls=m.group(1), name=m.group(2), expr=m.group(3), pred=bool(m.group(4)), where=where))
    # one entry per (kind, name, expr, pred)
    seen = {}
    for a in acc:
        seen.setdefault((a['kind'], a['name'], a['expr'], a['pred']), a)
    return list(seen.values())


ASSIGN = re.compile(r'\s*(=(?!=)|\+=|-=|\*=|/=|\|=|&=|\^=|<<=|>>=|\+\+|--)')


def sites(line, a, reverse):
    """-> [(tag, new_line)] for one source line."""
    out = []
    if 'RECOVERY' in line or 'ORIGINAL:' in line:
        return out
    code = line.split('//')[0]
    e, n = a['expr'], a['name']
    if a['kind'] == 'get' and not reverse:
        e = e.replace('this->', '')
        pat = re.escape(e) + (r'\s*!=\s*0' if a['pred'] else '') + (r'' if e.endswith((')', ']')) else r'\b(?!\s*[\(\[])')
        for m in re.finditer(r'(?<![\w])' + pat, code):
            pre = code[:m.start()].rstrip()
            if pre.endswith('&') and not pre.endswith('&&') and not e.startswith('&'):
                continue
            if e.startswith('&') and re.search(r'[\w\.\]>]$', code[:m.start()].rstrip()[-1:] or ' ') and not pre.endswith('&&'):
                continue
            if not a['pred'] and ASSIGN.match(code, m.end()):
                continue
            if pre.endswith('::') and not re.search(r'\w::$', pre):
                continue
            # a lone identifier preceded by a type name would be a declaration
            if re.search(r'\b(int|char|short|long|unsigned|bool|float|double|void|uint\d+_t|int\d+_t)\s*[\*&]?\s*$', pre):
                continue
            out.append(('get', line[:m.start()] + n + '()' + line[m.end():]))
    elif a['kind'] == 'get' and reverse:
        for m in re.finditer(r'(?<![\w~])' + re.escape(n) + r'\s*\(\s*\)', code):
            out.append(('rget', line[:m.start()] + e + (' != 0' if a['pred'] else '') + line[m.end():]))
    elif a['kind'] == 'set' and not reverse:
        m = re.match(r'^(\s*)((?:[\w\[\]\.]+(?:\.|->))?)' + re.escape(e) + r'\s*=(?!=)\s*(.+?);\s*(//.*)?$', line)
        if m and '=' not in m.group(3).replace('==', '').replace('!=', '').replace('<=', '').replace('>=', ''):
            out.append(('set', '%s%s%s(%s);' % (m.group(1), m.group(2), n, m.group(3))))
    elif a['kind'] == 'setk' and not reverse:
        m = re.match(r'^(\s*)((?:[\w\[\]\.]+(?:\.|->))?)' + re.escape(e) + r'\s*=\s*' + re.escape(a['val']) + r'\s*;\s*(//.*)?$', line)
        if m:
            out.append(('setk', '%s%s%s();' % (m.group(1), m.group(2), n)))
    elif a['kind'] == 'setk':
        m = re.match(r'^(\s*)((?:[\w\[\]\.]+(?:\.|->))?)' + re.escape(n) + r'\s*\(\s*\);\s*(//.*)?$', line)
        if m:
            out.append(('rsetk', '%s%s%s = %s;' % (m.group(1), m.group(2), e, a['val'])))
    else:
        m = re.match(r'^(\s*)((?:[\w\[\]\.]+(?:\.|->))?)' + re.escape(n) + r'\s*\((.+)\);\s*(//.*)?$', line)
        if m and m.group(3).count('(') == m.group(3).count(')'):
            out.append(('rset', '%s%s%s = %s;' % (m.group(1), m.group(2), e, m.group(3))))
    return out


def spans_of(text):
    L = text.split('\n')
    marks = [i for i, l in enumerate(L) if re.match(r'\s*// ORIGINAL: 0x', l)]
    return L, marks


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('feall'); ap.add_argument('--units'); ap.add_argument('--addr'); ap.add_argument('--list', action='store_true')
    ap.add_argument('--json'); ap.add_argument('--pairs', type=int, default=14); ap.add_argument('--no-reverse', action='store_true')
    ap.add_argument('--only', help='comma list of accessor names')
    a = ap.parse_args()
    acc = accessors()
    if a.only:
        acc = [x for x in acc if x['name'] in a.only.split(',')]
    print(len(acc), 'accessors', file=sys.stderr)
    d = json.load(open(a.feall))
    bad = [r for r in d if not r.get('exact') and r.get('diff') is not None]
    if a.units:
        bad = [r for r in bad if any(u in r['unit'] for u in a.units.split(','))]
    if a.addr:
        want = {int(x, 16) for x in a.addr.split(',')}
        bad = [r for r in bad if int(r['addr'], 16) in want]
    texts = {}
    fn_sites = {}   # (unit, addr) -> [(k, tag, accname, expr, newline)]
    for r in bad:
        u = r['unit']
        if u not in texts:
            texts[u] = open(R + '/' + u, encoding='latin-1').read()
        L, marks = spans_of(texts[u])
        idx = [i for i in marks if re.search(r'ORIGINAL: 0x' + r['addr'], L[i], re.I)]
        if not idx:
            continue
        i = idx[0]; j = next((m for m in marks if m > i), len(L))
        # a body holding other ORIGINAL markers (static objects, e.g. boom
        # 0x00504AA0) extends to its closing brace, as in fnsweep.span
        try:
            import armwo
            t = texts[u]; lo = sum(len(x) + 1 for x in L[:j])
            bs, be, _ = armwo.locate(t, '0x' + r['addr'][2:] if r['addr'].lower().startswith('0x') else '0x' + r['addr'])
            if bs < lo < be:
                j = t.count('\n', 0, be) + 1
        except BaseException:
            pass
        lst = []
        for k in range(i, j):
            s = L[k].strip()
            if s.startswith('//') or s.startswith('*') or s.startswith('/*'):
                continue
            for x in acc:
                for rev in ((False, True) if not a.no_reverse else (False,)):
                    for tag, new in sites(L[k], x, rev):
                        lst.append((k, tag, x['name'], x['expr'], new))
        if lst:
            fn_sites[(u, r['addr'], r['sym'])] = lst
    njobs = sum(len(v) for v in fn_sites.values())
    print(len(fn_sites), 'functions', njobs, 'single sites', file=sys.stderr)
    if a.list:
        for (u, ad, sym), lst in fn_sites.items():
            for k, tag, n, e, new in lst:
                print(u, ad, sym[:40], 'L%d' % (k + 1), tag, n, e, '|', new.strip()[:100])
        return
    base_pf = int(os.environ.get('FE_PFX_BASE', fe.PFX)); jobs = int(os.environ.get('FE_JOBS', '10'))
    LQ = queue.Queue()
    for l in range(jobs):
        LQ.put(base_pf + l)

    def evaluate(u, ad, edits):
        L = texts[u].split('\n')
        for k, new in edits:
            if L[k] == new:
                return None
            L[k] = new
        text = '\n'.join(L)
        idn = fe.ident(text, int(ad, 16))
        if not idn:
            return None
        lane = LQ.get()
        try:
            return sdeck.evaluate(u[4:] if u.startswith(('game/', 'libs/')) else u, int(ad, 16), idn[1], idn[2], text, lane)
        except Exception:
            return None
        finally:
            LQ.put(lane)

    results = []
    outj = []

    def report(u, ad, sym, base, kind, desc, key):
        tag = 'ERR' if key is None else ('EXACT' if key[4] == 0 and key[:4] == (0, 0, 0, 0) else
                                          ('WIN' if rk(key) < rk(base) else ('same' if rk(key) == rk(base) else 'worse')))
        print(tag, u, ad, sym[:40], kind, desc, base, '->', key, flush=True)
        outj.append(dict(tag=tag, unit=u, addr=ad, sym=sym, kind=kind, desc=desc, base=base, key=key))

    def do_function(item):
        (u, ad, sym), lst = item
        base = evaluate(u, ad, [])
        if base is None:
            return
        # singles
        singles = []
        with ThreadPoolExecutor(4) as ex:
            res = list(ex.map(lambda s: evaluate(u, ad, [(s[0], s[4])]), lst))
        for s, key in zip(lst, res):
            report(u, ad, sym, base, 'S', 'L%d %s %s<-%s' % (s[0] + 1, s[1], s[2], s[3]), key)
            if key is not None:
                singles.append((key, s))
        # groups: every site of one (direction, accessor) on distinct lines
        groups = {}
        for s in lst:
            groups.setdefault((s[1], s[2], s[3]), []).append(s)
        deck = []
        for g, ss in groups.items():
            # several sites on one line: apply sequentially to the line text
            if len(ss) < 2:
                continue
            bylines = {}
            for s in ss:
                bylines.setdefault(s[0], []).append(s)
            edits = []
            L = texts[u].split('\n')
            ok = True
            for k, sl in bylines.items():
                line = L[k]
                x = [y for y in acc_index.get((g[1], g[2]), [])]
                if not x:
                    ok = False; break
                for _ in range(len(sl)):
                    rr = sites(line, x[0], g[0] in ('rget', 'rset', 'rsetk'))
                    rr = [t for t in rr if t[0] == g[0]]
                    if not rr:
                        break
                    line = rr[0][1]
                edits.append((k, line))
            if ok and edits:
                deck.append(('A %s %s<-%s x%d' % (g[0], g[1], g[2], len(ss)), edits))
        singles.sort(key=lambda t: rk(t[0]))
        top = [s for k, s in singles if rk(k) <= rk(base)][:a.pairs]
        for s1, s2 in itertools.combinations(top, 2):
            if s1[0] == s2[0]:
                continue
            deck.append(('P L%d %s %s + L%d %s %s' % (s1[0] + 1, s1[1], s1[2], s2[0] + 1, s2[1], s2[2]), [(s1[0], s1[4]), (s2[0], s2[4])]))
        deck = deck[:100 + len(groups)]
        with ThreadPoolExecutor(4) as ex:
            res = list(ex.map(lambda dk: evaluate(u, ad, dk[1]), deck))
        for (desc, _), key in zip(deck, res):
            report(u, ad, sym, base, desc[0], desc[2:], key)

    acc_index = {}
    for x in acc:
        acc_index.setdefault((x['name'], x['expr']), []).append(x)
    items = sorted(fn_sites.items(), key=lambda kv: -len(kv[1]))
    with ThreadPoolExecutor(max(1, jobs // 4)) as ex:
        list(ex.map(do_function, items))
    if a.json:
        json.dump(outj, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
