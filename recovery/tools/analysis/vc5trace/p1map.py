#!/usr/bin/env python3
"""p1map.py: label the first scheduler pass's nodes (the x87 tuples before register allocation) with their
source line, operands and the issue order, so first-pass and allocation differences can be searched.

  uv run python p1map.py <scratch> <unit> <0xADDR> [--src ALT.cpp] [--pass 1|2|all] [--window N] [--edges]
  uv run python p1map.py <scratch> --log <s5-style log> --src <cpp> ...      (no compile)

Every tuple carries the source line of the statement it was lowered from (tuple+0x10), and the edge builder
visits each tuple's use list (+0x18) and definition list (+0x1C) before the window is scheduled. The dump hooks
the edge builder for both lists and logs, per operand, its kind and what it names:
  kind 1  a register or compiler temporary (symbol kind 3: `t<id>`; kind 1: a machine register)
  kind 2  a memory reference record (base symbol name + byte offset; `cell` records of one array share a base)
  kind 6  an indirection (`*[...]`, the address operand follows in the list)
plus sched5's node dump (priority, height, edges, issue cycle). Mnemonics come from the second pass (whose
tuples map to the listing): every opcode seen there names the first-pass tuples with the same opcode.
Tuple lines: a value's tuples carry the line of the statement that consumes them, so the operands of a
store can show the next statement's line (caviar_apply_rotation's products are one line late).
Caveat for --image: tuples whose operands the allocator rewrites (granted x87 candidates, `fstp x; fld x`
pairs merged into `fst x`) do not survive 1:1; such nodes show `img-` and the comparison is partial there.
Output per window: issue order `cycle orig op mnemonic line | defs <- uses | source text`.

--image: the second scheduler keeps the x87 instructions in the first pass's order (after stack assignment
every x87 node has an order edge to the next x87 node), so the image's x87 instruction sequence (fxch, fnstsw
left out) is the original first-pass order of the x87 tuples. Our first-pass x87 nodes are zipped with our own
x87 instructions (same order by that rule), aligned with the image's by text, and each first-pass window gets
the image's implied order of our nodes: `img` column = position in the image, `!` where the order differs.
Then, as implied5 does for the second pass, single changes (one node's priority or earliest cycle; with
--search-edges also one added edge) are tried in sched5's simulator and those that give the image's x87 order are listed."""
import sys, os, re, argparse
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sched5, run5, vc5trace

NOPS = 4


def opnd_exprs(lst):
    ex = []; e = lst
    for _ in range(NOPS):
        ex += [e, '[%s+8]' % e, '[%s+14]' % e, '[%s+18]' % e,
               '[[%s+14]+4]' % e, '[[%s+14]+1c]' % e, '[[%s+14]+24]' % e, '[[[[%s+14]+8]]+18]:s' % e,
               '[[[%s+14]]+18]:s' % e]
        e = '[%s]' % e
    return ' '.join(ex)


def cfg():
    return (sched5.cfg() +
            'b 3b45a use - ecx edx [edx+4] [edx+10] ' + opnd_exprs('[edx+18]') + '\n'
            'b 3b5ba def - ecx edx [edx+4] [edx+10] ' + opnd_exprs('[edx+1c]') + '\n')


def parse_ops(vals):
    """vals: list of (hex, str) from sched5.parse -> operand descriptions"""
    out = []
    for i in range(NOPS):
        g = vals[i * 9:(i + 1) * 9]
        if len(g) < 9 or g[0][0] in ('0', '?'): break
        h = lambda k: None if g[k][0] == '?' else int(g[k][0], 16)
        kind = (h(1) or 0) & 0xff; sym = h(2); x = h(3); skind = (h(4) or 0) & 0xff; sid = h(5); off = h(6)
        bname = (g[7][1] or '').strip('"') if g[7][1] is not None else None
        sname = (g[8][1] or '').strip('"') if g[8][1] is not None else None
        if kind == 1:
            out.append('t%x' % (sid or 0) if skind == 3 else (sname or 'r%x' % (sym or 0)))
        elif kind == 2:
            out.append('%s+%x' % (bname or sname or 'm%x' % (sym or 0), off or 0) if (off or 0) else (bname or sname or 'm%x' % (sym or 0)))
        elif kind == 6:
            out.append('*[+%x]' % (x or 0))
        elif kind == 7:
            out.append('#%x' % (x or 0))
        else:
            out.append('k%x' % kind)
    return out


def strs(path):
    """sched5.parse drops string values; re-read them: line -> list of (value, string-or-None)"""
    ev = []
    for l in open(path, errors='replace'):
        if not l.startswith('B '): continue
        name = l.split()[1]; rest = l.split(' esp=', 1)[1]
        rest = rest.split(' ', 1)[1] if ' ' in rest else ''
        vals = [(m.group(2), m.group(3)) for m in re.finditer(r' (\S+?)=([0-9a-f?]+)(?:"([^"]*)"|\{[^}]*\})?', ' ' + rest)]
        ev.append((name, vals))
    return ev


def load(log):
    """-> tab, wins, infos: infos[i] maps window i's tuples to (line, uses, defs). The edge builder runs over a
    window's tuples before its height pass and its scheduling, so its events precede the window's `win` event."""
    tab, wins = sched5.load(log)
    infos = []; cur = {}
    for name, v in strs(log):
        if name == 'win':
            infos.append(cur); cur = {}
        elif name in ('use', 'def'):
            tp = int(v[1][0], 16); line = int(v[3][0], 16) & 0xffff if v[3][0] != '?' else None
            d = cur.setdefault(tp, dict(line=line, uses=[], defs=[], op=int(v[2][0], 16)))
            d['uses' if name == 'use' else 'defs'] = parse_ops(v[4:])
    return tab, wins, infos


def mnemonics(wins, obj, sym):
    import implied5
    ours = implied5.ours_ins(obj, sym)
    p2 = [(i, w) for i, w in enumerate(wins) if w['issues'] and next(iter(w['nodes'].values()))['pass_'] == 2]
    seq = [w['nodes'][x] for i, w in p2 for x, c, sl in w['issues']]
    mn = {}
    for n, t in zip(seq, ours):
        if n['op'] is not None: mn.setdefault(n['op'], {}).setdefault(t.split()[0], 0); mn[n['op']][t.split()[0]] += 1
    out = {op: max(d, key=d.get) for op, d in mn.items() if max(d.values()) * 5 >= 3 * sum(d.values())}
    out.update(KNOWN)
    return out


# opcodes read from second-pass tuples against the listing (VOX_MatMult, VOX_RenderScene, caviar_apply_rotation)
KNOWN = {0x1: 'mov', 0x2: 'mov', 0xd: 'push', 0xe: 'call', 0xf: 'jcc', 0x12: 'lea', 0x2d: 'add', 0x2f: 'cmp', 0x33: 'test',
         0x46: 'fmul', 0x4b: 'fadd', 0x4d: 'fsub', 0x5f: 'fxch', 0x60: 'fld', 0x63: 'fstp', 0x77: 'fchs',
         0x56: 'fild', 0xc5: 'movsx', 0xd6: 'fsin', 0xd7: 'fcos', 0x179: 'head', 0x17b: 'end'}


def defline(lines, addr):
    """tuple lines count from the line that opens the function definition (its declarator): the first code
    line after the function's `// ORIGINAL:` marker block (1-based)"""
    tag = '// ORIGINAL: 0x%08X' % addr
    k = next((i for i, l in enumerate(lines) if l.startswith(tag)), None)
    if k is None: return 0
    incom = False
    for i in range(k, len(lines)):
        l = lines[i].strip()
        if incom:
            if '*/' in l: incom = False
            continue
        if l.startswith('/*') and '*/' not in l: incom = True; continue
        if not l or l.startswith('//') or l.startswith('*'): continue
        return i + 1
    return 0


def x87(t):
    m = t.split()[0] if t else ''
    return m.startswith('f') and m not in ('fxch', 'fnstsw', 'fstsw', 'fwait')


def tnorm(t):
    t = re.sub(r'0x[0-9a-f]{5,}|<[^>]*>|\?[^ \],]*@[^ \],]*', 'G', t)
    t = re.sub(r'st\(\d\)', 'st', t)
    return re.sub(r'esp \+ 0x[0-9a-f]+', 'esp+N', t)


def mclass(t):
    m = t.split()[0] if t else ''
    return {'fst': 'fstp', 'fcomp': 'fcompp', 'faddp': 'fadd', 'fmulp': 'fmul', 'fsubp': 'fsub', 'fsubr': 'fsub',
            'fsubrp': 'fsub', 'fdivp': 'fdiv', 'fdivr': 'fdiv', 'fdivrp': 'fdiv', 'cmp': 'test', 'sub': 'add',
            'xor': 'add', 'and': 'add', 'or': 'add', 'shl': 'add', 'sar': 'add', 'imul': 'add'}.get(m, m)


def label(nodes, ours):
    """align second-pass nodes (issue order) with our instructions: global alignment where a node matches an
    instruction of its opcode's mnemonic class (KNOWN, then learned from the first alignment); unknown opcodes
    match anything at a small cost. -> [(node index, instruction index)]"""
    ins = [mclass(t) for t in ours]
    def run(known):
        n, m = len(nodes), len(ins)
        INF = 10 ** 9
        D = [[0] * (m + 1) for _ in range(n + 1)]
        for i in range(1, n + 1): D[i][0] = i * 2
        for j in range(1, m + 1): D[0][j] = j * 2
        def cost(i, j):
            k = known.get(nodes[i]['op'])
            if k is None: return 1
            return 0 if k == ins[j] else 5
        for i in range(1, n + 1):
            Di, Dp = D[i], D[i - 1]
            for j in range(1, m + 1):
                Di[j] = min(Dp[j - 1] + cost(i - 1, j - 1), Dp[j] + 2, Di[j - 1] + 2)
        out = []; i, j = n, m
        while i > 0 and j > 0:
            if D[i][j] == D[i - 1][j - 1] + cost(i - 1, j - 1):
                if cost(i - 1, j - 1) < 5: out.append((i - 1, j - 1))
                i -= 1; j -= 1
            elif D[i][j] == D[i - 1][j] + 2: i -= 1
            else: j -= 1
        return out[::-1]
    known = {op: mclass(m) for op, m in KNOWN.items()}
    pairs = run(known)
    learn = {}
    for i, j in pairs:
        op = nodes[i]['op']
        if op is not None and op not in known: learn.setdefault(op, {}).setdefault(ins[j], 0); learn[op][ins[j]] += 1
    for op, d in learn.items():
        if max(d.values()) * 4 >= 3 * sum(d.values()): known[op] = max(d, key=d.get)
    return run(known)


def image_order(wins, obj, sym, text, addr):
    """first-pass node -> (our instruction index, image instruction index). A first-pass tuple survives into the
    second pass (same tuple object, rewritten operands), and second-pass issue order is our code order, so the
    tuple gives our instruction; ours and the image's instruction lists are aligned by (loose) text."""
    import difflib, implied5
    sys.path.insert(0, os.path.join(run5.R, 'recovery', 'tools'))
    import fe
    ours = implied5.ours_ins(obj, sym)
    _, lo, hi = fe.ident(text, addr)
    img = [implied5.norm(x[1]) for x in fe.imgdis(lo, hi)]
    p2 = [(i, w) for i, w in enumerate(wins) if w['issues'] and next(iter(w['nodes'].values()))['pass_'] == 2]
    nodes = [w['nodes'][x] for i, w in p2 for x, c, sl in w['issues']]
    note = '' if len(nodes) == len(ours) else 'note: %d second-pass nodes, %d instructions: aligned by mnemonic' % (len(nodes), len(ours))
    ourpos = {}
    for k, j in label(nodes, ours):
        tp = nodes[k]['tuple']
        if tp: ourpos.setdefault(tp, j)
    A = [tnorm(t) for t in ours]; B = [tnorm(t) for t in img]
    sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
    m = {}; used = set()
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            for k in range(i2 - i1): m[i1 + k] = j1 + k; used.add(j1 + k)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal': continue
        for k in range(i1, i2):     # inside a differing block: same text, nearest unused image instruction
            c = [j for j in range(max(0, j1 - 8), min(len(B), j2 + 8)) if B[j] == A[k] and j not in used]
            if c: j = min(c, key=lambda j: abs((j - j1) - (k - i1))); m[k] = j; used.add(j)
    res = {}
    for i, w in enumerate(wins):
        if not w['issues'] or next(iter(w['nodes'].values()))['pass_'] != 1: continue
        for x, c, sl in w['issues']:
            k = ourpos.get(w['nodes'][x]['tuple'])
            if k is not None: res[(i, x)] = (k, m.get(k), ours[k] if k < len(ours) else '?', img[m[k]] if m.get(k) is not None else '')
    return res, note


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('scratch'); ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?')
    ap.add_argument('--src'); ap.add_argument('--log'); ap.add_argument('--pass', dest='pass_', default='1')
    ap.add_argument('--base', type=int, help='line of the function definition (tuple lines count from it)')
    ap.add_argument('--window', type=int)
    ap.add_argument('--search-edges', action='store_true', help='with --image: also try one added edge per node pair (slow)')
    ap.add_argument('--image', action='store_true', help='compare with the image (x87 order) and search single changes'); ap.add_argument('--edges', action='store_true')
    a = ap.parse_args()
    src = os.path.abspath(a.src) if a.src else run5.R + '/' + a.unit
    lines = open(src, encoding='latin-1').read().split('\n')
    if a.log:
        log = a.log; obj = log[:-4] + '.obj'; sym = vc5trace.resolve('\n'.join(lines), int(a.addr, 16)) if a.addr else None
    else:
        sym = vc5trace.resolve('\n'.join(lines), int(a.addr, 16))
        c = 'fn %s\nb %x fn g [[eax]+18]:s\n' % (sym, vc5trace.HOOKS['fn'][0]) + cfg()
        log, obj, asm = run5.compile(a.scratch, c, src, unit=a.unit, tag='p1', fa=True)
    tab, wins, infos = load(log)
    base = a.base if a.base is not None else defline(lines, int(a.addr, 16)) if a.addr else 0
    mn = mnemonics(wins, obj, sym) if sym and os.path.exists(obj) else {}
    imgpos = {}
    if a.image:
        res, note = image_order(wins, obj, sym, '\n'.join(lines), int(a.addr, 16))
        if note: print(note)
        imgpos = {k: v[1] for k, v in res.items()}
    for i, w in enumerate(wins):
        N = w['nodes']; p = next(iter(N.values()))['pass_'] if N else 0
        if a.window is not None and i != a.window: continue
        if a.pass_ != 'all' and str(p) != a.pass_: continue
        if not w['issues']: continue
        print('== window %d pass %d (%d nodes, x87 depth at start %d)' % (i, p, len(N), w['depth0']))
        byaddr = {x: n['orig'] for x, n in N.items()}
        for x, cyc, slot in w['issues']:
            n = N[x]; t = (infos[i] if i < len(infos) else {}).get(n['tuple'], {}); ln = t.get('line'); ln = ln + base if ln is not None else None
            txt = lines[ln - 1].strip() if ln and 0 < ln <= len(lines) else ''
            e = ''
            if a.edges:
                e = '  -> ' + ' '.join('#%s:%d%s' % (byaddr.get(d, '?'), lat, '/k%x' % k if k else '') for d, lat, k in n['succ'])
            r = res.get((i, x)) if a.image else None
            col = ('ours%-4s img%-4s %-28s ' % (r[0] if r else '-', '-' if not r or r[1] is None else r[1], (r[2] if r else '')[:28])) if a.image else ''
            print('  %sc%-3d #%-3d %-4s %-6s L%-5s h%-3d p%6x  %-22s <- %-30s | %s%s' % (
                col, cyc, n['orig'], '%x' % n['op'] if n['op'] is not None else '-', mn.get(n['op'], '?'), ln, n.get('height', 0),
                n['prio'] or 0, ','.join(t.get('defs', [])), ','.join(t.get('uses', [])), txt[:70], e))
        if a.image and p == 1:
            r = search(tab, w, i, imgpos, a.search_edges)
            if r is None: print('  x87 order agrees with the image'); continue
            print('  first difference: ours #%d, image #%d' % r['first'])
            # collapse value ranges of one change
            seen = {}
            for hdesc in r['hits']: seen.setdefault(hdesc.split(' -> ')[0], []).append(hdesc.split(' -> ')[1])
            for k, v in seen.items(): print('  works: %s -> %s%s' % (k, v[0], ' .. %s (%d values)' % (v[-1], len(v)) if len(v) > 1 else ''))
            if not seen:
                print('  no single change works; closest (agreeing x87 prefix):')
                for pre, d in r['best']: print('    %3d  %s' % (pre, d))


def search(tab, w, i, imgpos, edges=False):
    """single changes that make sched5 issue this window's x87 nodes in the image's order"""
    N = w['nodes']
    # only the x87 nodes: their first-pass order is what the second pass keeps (integer nodes move again)
    xs = [x for x, c, sl in w['issues'] if imgpos.get((i, x)) is not None and (N[x]['typ'] & 0xf000) == 0x4000]
    target = sorted(xs, key=lambda x: imgpos[(i, x)])
    if target == xs: return None
    keep = set(xs)
    bo = {n['orig']: x for x, n in N.items()}
    prios = sorted(set(n['prio'] for n in N.values() if n['prio']))
    hits = []; best = []
    def trial(NN, desc):
        out = [x for x, c, sl in sched5.Sim(tab, dict(w, nodes=NN)).run() if x in keep]
        if out == target: hits.append(desc)
        best.append((next((k for k in range(min(len(out), len(target))) if out[k] != target[k]), len(target)), desc))
    def cp(): return {x: dict(n, succ=list(n['succ'])) for x, n in N.items()}
    for x in [x for x, c, sl in w['issues']]:
        n = N[x]
        for p in sorted(set([q + 1 for q in prios] + [q - 1 for q in prios])):
            if p > 0 and p != n['prio']:
                NN = cp(); NN[x]['prio'] = p; trial(NN, 'priority #%d %x -> %x' % (n['orig'], n['prio'], p))
        for e in range(0, 64):
            if e != (n['early'] or 0):
                NN = cp(); NN[x]['early'] = e; trial(NN, 'earliest #%d %d -> %d' % (n['orig'], n['early'] or 0, e))
    origs = sorted(bo) if edges else []
    for a_ in origs:
        for b_ in origs:
            if a_ >= b_ or bo[a_] == w['head'] or bo[b_] == w['end']: continue
            for lat in (0, 1):
                NN = cp(); NN[bo[a_]]['succ'].append((bo[b_], lat, 0)); NN[bo[b_]]['preds'] += 1
                trial(NN, 'edge #%d>#%d latency -> %d' % (a_, b_, lat))
    first = next(k for k in range(len(xs)) if xs[k] != target[k])
    return dict(first=(N[xs[first]]['orig'], N[target[first]]['orig']), hits=hits, best=sorted(best, reverse=True)[:5])


if __name__ == '__main__':
    main()
