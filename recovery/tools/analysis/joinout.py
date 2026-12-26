#!/usr/bin/env python3
"""joinout.py <unit> <0xADDR> [--list] [--show KEY] [--write KEY] [--pairs] [--max N] [--out F]
           | --tree --from FEALL.json [unit ..] [--json F] [--pairs]
Shared-join screen (Menu::on_key_click 247c2d3851; MATCHING_GUIDE 3.7 "Write duplicated tails out in full").
Two spellings, each fed to sdeck's structural key (EH, named calls, jcc/jmp/call/ret counts, hunks, rows):
  out  a label reached by 2+ predecessors (its `goto` sites and the fallthrough from the statement before it):
       the label block (the statements after the label up to its first terminating statement, return /
       break / continue / goto, or the end of a loop body (= continue), a switch body (= break) or a void
       function) written out, as its own `{ }` block so declarations stay per copy, at subsets of the goto
       sites (the fallthrough copy is the original block). Once every goto is written out the label goes
       (and the block too when nothing falls into it).
  in   the reverse: identical statement runs (2+ statements, ending in return/break/continue/goto) in two or
       more lists: the last copy keeps its code under a new label `jo_N:`, the others become `goto jo_N;`
       (VC6 keeps the copy written last); also the first copy kept.
Semantics guard (bug for bug): a copied break/continue must bind the same loop/switch at every site, every
identifier of the block that names a local must resolve to the same declaration at every site, blocks with
labels, case labels or string literals (a copied literal is a second literal: units are unpooled) are
skipped, as are blocks over 15 statements. Variants that do not compile are dropped.
--pairs adds every pair of the single variants that beat the base. --tree runs every non-exact function of a
feall json that has a candidate; prints BASE/BEST keys and keeps the best text under --outdir.
Env: FE_PFX_BASE, FE_JOBS."""
import sys, os, re, json, argparse, itertools, collections, io, contextlib
H = os.path.dirname(os.path.abspath(__file__))
T = os.path.dirname(H)
R = os.path.dirname(os.path.dirname(T))
sys.path.insert(0, T)
sys.path.insert(0, H)
from armwo import Parser, N, walk, terminates, locate, Ed, txt, reindent, norm, children_of, tokenize

MAXSTMT = 15
NEXT = os.environ.get('JO_NEXT', '1') == '1'  # a block running into the next label is copied with `goto NEXT;`
KW = {'if', 'else', 'while', 'for', 'do', 'switch', 'return', 'goto', 'break', 'continue', 'case', 'default',
      'sizeof', 'new', 'delete', 'this', 'true', 'false', 'NULL', 'const', 'int', 'char', 'unsigned', 'short',
      'long', 'static', 'void', 'struct', 'class', 'operator'}
DECL = re.compile(r'^\s*(?:(?:const|static|unsigned|signed|register|volatile|struct|class)\s+)*'
                  r'[A-Za-z_][\w:]*(?:\s*<[^;=()]*>)?(?:\s+const)?[\s\*&]+(?:const\s+)?([A-Za-z_]\w*)\s*(?:=|;|\[|\(|,)')


# ---------------------------------------------------------------- tree with parents
def index(root):
    par = {}
    for n in walk(root):
        for c in children_of(n):
            par[id(c)] = n
    return par


def ancestors(n, par):
    out = []
    while id(n) in par:
        n = par[id(n)]
        out.append(n)
    return out


def ctx(n, par):
    """(innermost loop, innermost loop-or-switch) enclosing n"""
    loop = brk = None
    for a in ancestors(n, par):
        if a.kind == 'loop':
            if brk is None:
                brk = a
            if a.lk != 'switch' and loop is None:
                loop = a
    return loop, brk


def escapes(nodes):
    """does the run contain a break / continue that binds outside it? -> (uses_break, uses_continue)"""
    ub = uc = False
    def go(n, inloop, insw):
        nonlocal ub, uc
        if n.kind == 'simple':
            if n.sk == 'break' and not inloop and not insw:
                ub = True
            if n.sk == 'continue' and not inloop:
                uc = True
            return
        if n.kind == 'loop':
            for c in children_of(n):
                go(c, inloop or n.lk != 'switch', insw or n.lk == 'switch')
            return
        for c in children_of(n):
            go(c, inloop, insw)
    for n in nodes:
        go(n, False, False)
    return ub, uc


def decls(body, root, par):
    """name -> [(declaring node, its list block)]; for-init declarations bind to the loop"""
    out = collections.defaultdict(list)
    for n in walk(root):
        if n.kind == 'simple' and n.sk == 'expr':
            s = txt(body, n)
            m = DECL.match(s)
            if m and m.group(1) not in KW and not s.lstrip().startswith(('return', 'delete', 'goto')):
                # a, b, c declarators of one statement
                head = s[:m.start(1)]
                names = [m.group(1)] + re.findall(r',\s*[\*&]*\s*([A-Za-z_]\w*)\s*(?==|,|;|\[)', s[m.end(1):])
                for nm in names:
                    out[nm].append((n, par.get(id(n))))
        elif n.kind == 'loop' and n.lk == 'for':
            hs = body[n.s:n.body.s]
            m = re.match(r'\s*for\s*\(\s*' + DECL.pattern[2:], hs)
            if m:
                out[m.group(1)].append((n, n))
    return out


def binding(name, site, D, par, body):
    """the declaration of name visible at site (nearest enclosing scope, declared before site), or None"""
    anc = [site] + ancestors(site, par)
    best = None
    for dn, blk in D.get(name, ()):
        if blk is None:
            continue
        if blk in anc and dn.s <= site.s:
            depth = anc.index(blk)
            if best is None or depth < best[0] or (depth == best[0] and dn.s > best[1].s):
                best = (depth, dn)
    return best[1] if best else None


def idents(code):
    return {v for k, v, a, b in tokenize(code) if k == 'id' and v not in KW}


def same_bindings(code, sites, D, par, body):
    names = [nm for nm in idents(code) if nm in D]
    for nm in names:
        b = {id(binding(nm, s, D, par, body)) if binding(nm, s, D, par, body) else None for s in sites}
        if len(b) > 1:
            return False
    return True


def stmt_count(nodes):
    return sum(1 for x in nodes for y in walk(x) if y.kind == 'simple')


# ---------------------------------------------------------------- out: label blocks written at their sites
def gen_out(body, root, isvoid, cap=16):
    par = index(root)
    D = decls(body, root, par)
    out = []
    gotos = collections.defaultdict(list)
    for g in walk(root):
        if g.kind == 'simple' and g.sk == 'goto':
            gotos[g.target].append(g)
    for blk in [n for n in walk(root) if n.kind == 'block']:
        ch = blk.ch
        for i, lab in enumerate(ch):
            if lab.kind != 'label' or not gotos.get(lab.name):
                continue
            L = lab.name
            seg = []
            term = None
            for x in ch[i + 1:]:
                if x.kind == 'label' and seg:
                    term = 'next'  # runs into the next label: the copy ends in `goto NEXT;`
                    nxt = x.name
                    break
                if x.kind in ('label', 'case'):
                    term = 'stop'
                    break
                seg.append(x)
                if terminates(x):
                    term = 'own'
                    break
            if term == 'stop' or not seg:
                print('  skip %s: runs into a label' % L)
                continue
            extra = ''
            if term == 'next':
                if not NEXT:
                    print('  skip %s: runs into label %s' % (L, nxt))
                    continue
                extra = '\ngoto %s;' % nxt
            if term is None:
                pb = par.get(id(blk))
                if blk is root:
                    if not isvoid:
                        print('  skip %s: falls off a non-void end' % L)
                        continue
                    extra = '\nreturn;'
                elif pb is not None and pb.kind == 'loop' and pb.body is blk:
                    extra = '\nbreak;' if pb.lk == 'switch' else '\ncontinue;'
                else:
                    print('  skip %s: falls out of a nested block' % L)
                    continue
            if stmt_count(seg) > MAXSTMT:
                print('  skip %s: %d statements' % (L, stmt_count(seg)))
                continue
            code = '\n'.join(txt(body, x) for x in seg) + extra
            if '"' in code or any(y.kind == 'label' for x in seg for y in walk(x)):
                print('  skip %s: literal or label in block' % L)
                continue
            if any(g.s >= seg[0].s and g.e <= seg[-1].e for g in gotos[L]):
                print('  skip %s: block jumps to itself' % L)
                continue
            fall = i > 0 and ch[i - 1].kind != 'case' and not terminates(ch[i - 1]) and not (
                ch[i - 1].kind == 'label')
            sites = gotos[L]
            ub, uc = escapes(seg)
            ub = ub or extra == '\nbreak;'
            uc = uc or extra == '\ncontinue;'
            lc = ctx(lab, par)
            bad = []
            for g in sites:
                gc = ctx(g, par)
                if (ub and gc[1] is not lc[1]) or (uc and gc[0] is not lc[0]):
                    bad.append(g)
            ok = [g for g in sites if g not in bad]
            ok = [g for g in ok if same_bindings(code, [g, seg[0]], D, par, body)]
            if not ok:
                print('  skip %s: no site with the same break/continue/locals context' % L)
                continue
            npred = len(sites) + (1 if fall else 0)
            print('  label %s: %d gotos (%d eligible)%s, %d statements' % (L, len(sites), len(ok), ' + fallthrough' if fall else '', stmt_count(seg)))
            n = len(ok)
            if n <= 4:
                cbs = [c for c in itertools.product((0, 1), repeat=n) if any(c)]
            else:
                cbs = [tuple(1 if q == k else 0 for q in range(n)) for k in range(n)] + [tuple([1] * n)] + \
                      [tuple(0 if q == k else 1 for q in range(n)) for k in range(n)]
            for cb in cbs[:cap]:
                ed = Ed(body)
                for g, c in zip(ok, cb):
                    if c:
                        ed.rep(g.s, g.e, '{\n%s\n}' % code)
                if all(cb) and n == len(sites):
                    if fall:
                        ed.rep(lab.s, lab.e, '')
                    else:
                        ed.rep(lab.s, seg[-1].e, '')
                out.append(('out:%s:%s' % (L, ''.join(map(str, cb))), ed.text()))
    return out


# ---------------------------------------------------------------- in: identical runs joined at one label
def gen_in(body, root, isvoid):
    par = index(root)
    D = decls(body, root, par)
    lists_ = [n for n in walk(root) if n.kind == 'block']
    ends = collections.defaultdict(list)  # terminator text -> [(block, index)]
    for blk in lists_:
        for j, x in enumerate(blk.ch):
            if x.kind == 'simple' and x.sk in ('return', 'break', 'continue', 'goto'):
                ends[norm(txt(body, x))].append((blk, j))
    out = []
    seen = set()
    used = set(re.findall(r'\bjo_(\d+)\b', body))
    k = 0
    for key, occ in ends.items():
        if len(occ) < 2:
            continue
        # group occurrences by their common run length
        for a, b in itertools.combinations(occ, 2):
            (ba, ja), (bb, jb) = a, b
            m = 0
            while ja - m >= 0 and jb - m >= 0:
                xa, xb = ba.ch[ja - m], bb.ch[jb - m]
                if xa.kind in ('label', 'case') or xb.kind in ('label', 'case'):
                    break
                if xa is xb or norm(txt(body, xa)) != norm(txt(body, xb)):
                    break
                if ba is bb and ja - m <= jb and jb - m <= ja:
                    break
                m += 1
            for L in sorted({m, 2}):
                if L < 2 or L > m:
                    continue
                runs = []
                code = None
                for blk, j in occ:
                    if j - L + 1 < 0:
                        continue
                    seg = blk.ch[j - L + 1:j + 1]
                    c = '\n'.join(norm(txt(body, x)) for x in seg)
                    if code is None:
                        code = '\n'.join(norm(txt(body, x)) for x in ba.ch[ja - L + 1:ja + 1])
                    if c == code and not any(x.kind in ('label', 'case') for x in seg):
                        runs.append(seg)
                if len(runs) < 2:
                    continue
                sig = (code, len(runs))
                if sig in seen:
                    continue
                seen.add(sig)
                raw = '\n'.join(txt(body, x) for x in runs[0])
                if '"' in raw or stmt_count(runs[0]) > MAXSTMT:
                    continue
                if any(x.kind == 'simple' and x.sk == 'expr' and DECL.match(txt(body, x)) for x in runs[0]):
                    continue  # a goto into a run would cross its declaration
                runs.sort(key=lambda s: s[0].s)
                # break/continue context and locals must agree
                ub, uc = escapes(runs[0])
                cx = [ctx(s[0], par) for s in runs]
                if (ub and len({id(c[1]) for c in cx}) > 1) or (uc and len({id(c[0]) for c in cx}) > 1):
                    continue
                if not same_bindings(raw, [s[0] for s in runs], D, par, body):
                    continue
                for keep in sorted({len(runs) - 1, 0}):
                    while 'jo_%d' % k in ['jo_' + u for u in used]:
                        k += 1
                    lab = 'jo_%d' % k
                    k += 1
                    ed = Ed(body)
                    for q, s in enumerate(runs):
                        if q == keep:
                            ed.rep(s[0].s, s[0].s, '%s:\n' % lab)
                        else:
                            ed.rep(s[0].s, s[-1].e, 'goto %s;' % lab)
                    out.append(('in:%d:%dx%d:k%d' % (runs[0][0].s, L, len(runs), keep), ed.text()))
    return out


def build(t, addr, only=('out', 'in'), verbose=True):
    bs, be, isvoid = locate(t, addr)
    body = t[bs + 1:be - 1]
    try:
        root = N('block', 0, len(body), ch=Parser(body).stmts(end='\x00'))
    except Exception as e:
        if verbose:
            print('PARSE', addr, e)
        return None
    vs = []
    f = io.StringIO()
    with contextlib.redirect_stdout(f if not verbose else sys.stdout):
        if 'out' in only:
            vs += gen_out(body, root, isvoid)
        if 'in' in only:
            vs += gen_in(body, root, isvoid)
    deck = [('base', t)]
    seen = {norm(body)}
    for k, b in vs:
        if norm(b) in seen:
            continue
        seen.add(norm(b))
        deck.append((k, t[:bs + 1] + reindent(body, b) + t[be - 1:]))
    return deck


def combine(t, addr, keys, deck):
    """apply two single variants together (both are edits of the same body): a 3-way line merge"""
    import difflib
    d = dict(deck)
    base = t.split('\n')
    out = None
    a, b = d[keys[0]].split('\n'), d[keys[1]].split('\n')
    sa = difflib.SequenceMatcher(None, base, a, autojunk=False).get_opcodes()
    sb = difflib.SequenceMatcher(None, base, b, autojunk=False).get_opcodes()
    ch = []
    for tag, i1, i2, j1, j2 in sa:
        if tag != 'equal':
            ch.append((i1, i2, a[j1:j2]))
    for tag, i1, i2, j1, j2 in sb:
        if tag != 'equal':
            ch.append((i1, i2, b[j1:j2]))
    ch.sort()
    for x, y in zip(ch, ch[1:]):
        if y[0] < x[1] or y[0] == x[0] or y[0] == x[1] and y[0] == y[1]:
            return None  # overlapping or touching edits (an insertion at a replaced range's edge)
    res = list(base)
    for i1, i2, new in sorted(ch, reverse=True):
        res[i1:i2] = new
    return '\n'.join(res)


def screen(unit, addr, pairs=False, maxn=60, verbose=True):
    import sdeck, fe
    t = open(R + '/' + unit, encoding='latin-1').read()
    deck = build(t, addr, verbose=verbose)
    if deck is None or len(deck) == 1:
        return None
    deck = deck[:maxn + 1]
    _, lo, hi = fe.ident(t, int(addr, 16))
    with contextlib.redirect_stdout(io.StringIO()):
        res = sdeck.run(unit[4:] if unit.startswith(('game/', 'libs/')) else unit, int(addr, 16), lo, hi, deck)
    d = dict(res)
    bk = d.get('base')
    if bk is None:
        return None
    wins = [(k, v) for k, v in res if v is not None and k != 'base' and v < bk]
    if pairs and len(wins) >= 2:
        extra = []
        for (k1, _), (k2, _) in itertools.combinations(wins[:6], 2):
            if k1.rsplit(':', 1)[0] == k2.rsplit(':', 1)[0]:
                continue  # two spellings of the same join
            txt2 = combine(t, addr, (k1, k2), deck)
            if txt2:
                extra.append(('%s+%s' % (k1, k2), txt2))
        if extra:
            deck += extra
            with contextlib.redirect_stdout(io.StringIO()):
                r2 = sdeck.run(unit[4:] if unit.startswith(('game/', 'libs/')) else unit, int(addr, 16), lo, hi, [('base', t)] + extra)
            res = sorted([x for x in res if x[0] != 'base'] + r2, key=lambda kv: (kv[1] is None, kv[1] or ()))
            d = dict(res)
            bk = d['base']
            wins = [(k, v) for k, v in res if v is not None and k != 'base' and v < bk]
    nfail = sum(1 for k, v in res if v is None)
    return dict(unit=unit, addr=addr, n=len(deck) - 1, fail=nfail, base=bk, wins=wins[:8], deck=dict(deck),
                all=[(k, v) for k, v in res])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('unit', nargs='?')
    ap.add_argument('addr', nargs='?')
    ap.add_argument('--list', action='store_true')
    ap.add_argument('--show')
    ap.add_argument('--write')
    ap.add_argument('--pairs', action='store_true')
    ap.add_argument('--max', type=int, default=60)
    ap.add_argument('--out')
    ap.add_argument('--tree', action='store_true')
    ap.add_argument('--from', dest='src')
    ap.add_argument('--units', nargs='*', default=[])
    ap.add_argument('--json')
    ap.add_argument('--outdir')
    a = ap.parse_args()
    os.chdir(R)
    if a.tree:
        rows = [r for r in json.load(open(a.src)) if not r['exact'] and r['diff'] > 0 and r['addr'] != '?']
        if a.units:
            rows = [r for r in rows if r['unit'] in a.units or os.path.basename(r['unit']) in a.units]
        report = []
        for r in rows:
            unit, addr = r['unit'], '0x' + r['addr']
            t = open(R + '/' + unit, encoding='latin-1').read()
            try:
                deck = build(t, addr, verbose=False)
            except SystemExit:
                continue
            if not deck or len(deck) == 1:
                continue
            res = screen(unit, addr, a.pairs, a.max, verbose=False)
            if not res:
                continue
            best = res['wins'][0] if res['wins'] else None
            print('%-28s %s %-30s n=%d fail=%d base=%s best=%s' % (unit[4:], addr, r['sym'][:30], res['n'], res['fail'],
                  res['base'], ('%s %s' % (best[1], best[0])) if best else '-'), flush=True)
            if best and a.outdir:
                os.makedirs(a.outdir, exist_ok=True)
                open('%s/%s.cpp' % (a.outdir, addr), 'w', encoding='latin-1').write(res['deck'][best[0]])
            report.append(dict(unit=unit, addr=addr, sym=r['sym'], n=res['n'], fail=res['fail'], base=res['base'],
                               wins=res['wins']))
        if a.json:
            json.dump(report, open(a.json, 'w'), indent=1)
        return 0
    unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
    t = open(R + '/' + unit, encoding='latin-1').read()
    deck = build(t, a.addr)
    if deck is None:
        return 2
    if a.list:
        for k, _ in deck[1:]:
            print(k)
        return 0
    if a.show or a.write:
        import difflib
        v = dict(deck).get(a.show or a.write)
        if v is None and '+' in (a.show or a.write):
            v = combine(t, a.addr, (a.show or a.write).split('+'), deck)
        for ln in difflib.unified_diff(t.split('\n'), v.split('\n'), lineterm='', n=2):
            print(ln)
        if a.write:
            open(R + '/' + unit, 'w', encoding='latin-1').write(v)
            print('WROTE', a.write)
        return 0
    res = screen(unit, a.addr, a.pairs, a.max)
    if not res:
        print('no variants')
        return 0
    for k, v in res['all'][:12]:
        print(v, k)
    print('BASE', res['base'], 'variants', res['n'], 'fail', res['fail'])
    for k, v in res['wins']:
        print('WIN', v, k)
    if res['wins'] and a.out:
        open(a.out, 'w', encoding='latin-1').write(res['deck'][res['wins'][0][0]])
    return 0


if __name__ == '__main__':
    sys.exit(main())
