"""accobj.py FEALL.json [--max-diff N] [--addr A,..] [--max-sites K] [--json OUT]

Where would an inline member accessor change a non-exact function? A screen for accessors we have no name
for yet: every member access `X.f` / `p->f` / implicit-this `f_` in the function's span is respelled, one site
at a time, through a probe `acc_obj_probe(X).f` (`template <class T> inline T &acc_obj_probe(T &o)`), which
gives the access the inline level and the object reference an inline accessor `X.f()` would (the do_join
ClassList::num rule, MATCHING_GUIDE 4.0zi). The probe is declared in the base too, so the front-end symbol
counter does not move. WIN = sdeck key (EH, named calls, branch counts, hunks, rows) below the base. A WIN is
a place to look for an original accessor name (Mac witness, sibling units), not a name: never commit the probe.
Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1."""
import sys, os, re, json, argparse, queue
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S); R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, sdeck


def rk(k):
    # the named-call rung reads unreliably when callees.py runs in several threads at once: rank without it
    return (k[0],) + tuple(k[2:5])

PROBE = 'template <class T> inline T &acc_obj_probe(T &o) { return o; }'
KW = {'return', 'sizeof', 'case', 'else', 'new', 'delete', 'if', 'while', 'for', 'switch'}
MEM = re.compile(r'(?<![\w\.>:])(this|[A-Za-z_]\w*(?:\[[^\[\]]*\])?)(\.|->)([A-Za-z_]\w*)\b(?!\s*\()')
BARE = re.compile(r'(?<![\w\.>:~])([a-z]\w*_)\b(?!\s*[\(:])')


def sites(line):
    out = []
    if 'RECOVERY' in line or 'ORIGINAL:' in line:
        return out
    code = line.split('//')[0]
    for m in MEM.finditer(code):
        x = m.group(1)
        if x in KW:
            continue
        obj = x if m.group(2) == '.' else '*' + x
        out.append('%sacc_obj_probe(%s).%s%s' % (line[:m.start()], obj, m.group(3), line[m.end():]))
    for m in BARE.finditer(code):
        if code[m.end():m.end() + 1] == '.' and False:
            continue
        out.append('%sacc_obj_probe(*this).%s%s' % (line[:m.start()], m.group(1), line[m.end():]))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('feall'); ap.add_argument('--max-diff', type=int, default=60); ap.add_argument('--min-diff', type=int, default=1); ap.add_argument('--addr')
    ap.add_argument('--max-sites', type=int, default=150); ap.add_argument('--json'); ap.add_argument('--list', action='store_true')
    a = ap.parse_args()
    d = json.load(open(a.feall))
    bad = [r for r in d if not r.get('exact') and r.get('diff') is not None and a.min_diff <= r['diff'] <= a.max_diff]
    if a.addr:
        want = {int(x, 16) for x in a.addr.split(',')}
        bad = [r for r in d if int(r['addr'], 16) in want and not r.get('exact')]
    texts = {}; work = []
    for r in bad:
        u = r['unit']
        if u not in texts:
            t = open(R + '/' + u, encoding='latin-1').read().split('\n')
            inc = max([i for i, l in enumerate(t[:400]) if l.startswith('#include')] or [0])
            texts[u] = (t, inc)
        L, inc = texts[u]
        marks = [i for i, l in enumerate(L) if re.match(r'\s*// ORIGINAL: 0x', l)]
        idx = [i for i in marks if re.search(r'ORIGINAL: 0x' + r['addr'], L[i], re.I)]
        if not idx:
            continue
        i = idx[0]; j = next((m for m in marks if m > i), len(L))
        lst = []
        for k in range(i, j):
            s = L[k].strip()
            if s.startswith(('//', '*', '/*', '#')):
                continue
            for new in sites(L[k]):
                lst.append((k, new))
        if lst:
            work.append((r, lst[:a.max_sites]))
    print(len(work), 'functions', sum(len(w[1]) for w in work), 'sites', file=sys.stderr)
    if a.list:
        for r, lst in work:
            for k, new in lst:
                print(r['addr'], r['sym'][:40], 'L%d' % (k + 1), new.strip()[:110])
        return
    base_pf = int(os.environ.get('FE_PFX_BASE', fe.PFX)); jobs = int(os.environ.get('FE_JOBS', '10'))
    LQ = queue.Queue()
    for l in range(jobs):
        LQ.put(base_pf + l)

    def evaluate(u, ad, edit):
        L, inc = texts[u]; L = list(L)
        if edit:
            L[edit[0]] = edit[1]
        L.insert(inc + 1, PROBE)
        text = '\n'.join(L)
        idn = fe.ident(text, int(ad, 16))
        if not idn:
            return None
        lane = LQ.get()
        try:
            return sdeck.evaluate(u[4:] if u.startswith('src/') else u, int(ad, 16), idn[1], idn[2], text, lane)
        except Exception:
            return None
        finally:
            LQ.put(lane)
    outj = []

    def do(item):
        r, lst = item
        u, ad = r['unit'], r['addr']
        base = evaluate(u, ad, None)
        if base is None:
            print('BASEERR', u, ad, r['sym'][:40], flush=True); return
        with ThreadPoolExecutor(4) as ex:
            res = list(ex.map(lambda s: evaluate(u, ad, s), lst))
        for (k, new), key in zip(lst, res):
            tag = 'ERR' if key is None else ('EXACT' if key[:5] == (0, 0, 0, 0, 0) else
                                              ('WIN' if rk(key) < rk(base) else ('same' if rk(key) == rk(base) else 'worse')))
            if tag in ('WIN', 'EXACT'):
                print(tag, u, ad, r['sym'][:40], 'L%d' % (k + 1), base, '->', key, '|', new.strip()[:120], flush=True)
            outj.append(dict(tag=tag, unit=u, addr=ad, sym=r['sym'], line=k + 1, new=new, base=base, key=key))
    with ThreadPoolExecutor(max(1, jobs // 4)) as ex:
        list(ex.map(do, work))
    if a.json:
        json.dump(outj, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main()
