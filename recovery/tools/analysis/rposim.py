"""rposim.py: predict VC6's block order (BACKEND 9.5) and compare it with the image.

    VC6TRACE_LANE=18 uv run python rposim.py <unit> <0xADDR> [--src ALT.cpp] [--all] [--scratch DIR]
    uv run python rposim.py --log TRACE.log --asm TRACE.asm --func DECORATED      (an existing trace)

Traces the function with vc6trace (hooks `a`, rva 50b5: the `:J` walk before 0x1072ac58's relink; `c`, rva 5165:
after the loop pull). One block per label or after a jump; a conditional block's successors are its jump target,
then its fall-through; switch: see SWITCH. DFS from the entry, reverse postorder, then the loop pull of
0x10743d11 replayed exactly (`pull`, BACKEND 9.5 round 8). This is the flow-graph pass's order only: the branch
optimiser and 9.4 placement run afterwards, so confirm a screen with a compile. Prints the model check against walk `c`, the label inversions against image order (labels keyed
through fe's alignment), and the user labels (L_xxxxxx) out of image address order with where the DFS first reaches
them. A front-end `if (c) goto L;` is `cX jL LX` here: L is reached after everything the goto skips to."""
import argparse, os, re, subprocess, sys


def stream(log, hook, which=0):
    hits = []
    for l in open(log, errors='replace'):
        p = l.split()
        if l.startswith('B ') and len(p) > 1 and p[1] == hook:
            m = re.search(r'\{(.*)\}', l)
            hits.append(m.group(1).split())
    return hits[which] if hits else None


SPLIT_LABELS = False


def blocks(toks):
    """-> list of blocks: dict(labels=[..], term=('c'|'j'|'r'|'S'|None, target), first=index)"""
    B = []; cur = None
    for t in toks:
        k = t[0]
        if k == 'L':
            if cur is None or cur['body'] or SPLIT_LABELS:
                cur = dict(labels=[], body=0, term=None); B.append(cur)
            cur['labels'].append(int(t[1:], 16))
        else:
            if cur is None:
                cur = dict(labels=[], body=0, term=None); B.append(cur)
            cur['body'] += 1
            if k in 'cj' or (k == 'r' and RET_ENDS):
                cur['term'] = (k, int(t[1:], 16) if k in 'cj' and len(t) > 1 else None)
                cur = None
            elif k == 'S':
                d, cs = t[1:].split('/')
                cur['term'] = ('S', int(d, 16) if d else None, [int(x.split(':')[0], 16) for x in cs.split(',') if x])
                cur = None
    return B


SWITCH = 'label4'  # switch successors (traced): 4+ cases by descending label number, fewer in case-value order;
                   # the default after the cases
RET_ENDS = False
NEW_JUMPS = ''   # 'run,cut': model the jump blocks a cut adds (no effect on any traced order)
EXIT = 10 ** 9
DEDUP = True      # duplicate case targets: visited once


def rpo(B, succ_order='target-first', flips=()):
    where = {}
    for i, b in enumerate(B):
        for n in b['labels']: where[n] = i
    def succs(i):
        b = B[i]; t = b['term']; s = []
        tgt = where.get(t[1]) if t and t[1] is not None else None
        fall = i + 1 if i + 1 < len(B) and (not t or t[0] == 'c') else None
        if t and t[0] == 'S':
            cs = [where.get(x) for x in t[2]]; d = where.get(t[1]) if t[1] is not None else None
            sw = SWITCH
            if sw.startswith('label'):  # label: cases by descending label number; labelN: only with N or more cases
                n = int(sw[5:] or 0)
                cs = sorted(set(cs), key=lambda i: -max(B[i]['labels'])) if len(cs) >= n else cs
                sw = 'cases-default'
            if sw.startswith('auto'):   # auto<N>[d]: N or more cases visit in reverse
                n = int(sw[4:].rstrip('d')); r = len(cs) >= n
                sw = ('rcases' if r else 'cases') + '-default'
                if SWITCH.endswith('d'): sw = 'default-' + sw.split('-')[0]
            if DEDUP: cs = list(dict.fromkeys(cs))
            s = {'cases-default': cs + [d], 'default-cases': [d] + cs, 'rcases-default': cs[::-1] + [d],
                 'default-rcases': [d] + cs[::-1]}[sw]
            return [x for x in s if x is not None]
        if (succ_order == 'target-first') != (i in flips): s = [tgt, fall]
        else: s = [fall, tgt]
        return [x for x in s if x is not None]
    seen = [False] * len(B); post = []; on = {0}
    stack = [(0, iter(succs(0)))]; seen[0] = True; rpo.parent = {0: None}; rpo.back = []
    while stack:
        n, it = stack[-1]
        for m in it:
            if m in on: rpo.back.append((n, m))
            if not seen[m]:
                seen[m] = True; rpo.parent[m] = n; on.add(m); stack.append((m, iter(succs(m)))); break
        else:
            stack.pop(); post.append(n); on.discard(n)
    order = post[::-1]
    unreached = [i for i in range(len(B)) if not seen[i]]
    return order + unreached, succs


def labels_in(B, order):
    out = []
    for i in order: out.extend(B[i]['labels'])
    return out


def label_offsets(asm, func):
    """label number -> our code offset (the next instruction's listing offset)."""
    out, pend, on = {}, [], False
    for l in open(asm, errors='replace'):
        if ' PROC NEAR' in l: on = func in l
        if not on: continue
        m = re.match(r'^\$(?:\w*?\$)?L?(\d+):', l)
        if m: pend.append(int(m.group(1))); continue
        m = re.match(r'^  ([0-9a-f]{5})\t', l)
        if m and pend:
            for n in pend: out[n] = int(m.group(1), 16)
            pend = []
    return out


def image_keys(obj, text, addr, asm, func):
    """label number -> image offset of the aligned instruction at (or after) the label, through fe's alignment."""
    sys.path.insert(0, os.path.dirname(HERE)); import fe
    res = fe.evaluate(fe.Coff(open(obj, 'rb').read()), text, addr)
    m = {}; pend = []
    for k, o, c in res['rows']:
        if c is not None: pend.append(c[0])
        if k == '  ':
            for x in pend: m[x] = o[0]
            pend = []
    offs = label_offsets(asm, func)
    # moved code is not in the alignment: key it by a unique match of the next W instructions' text
    O = [r[1] for r in res['rows'] if r[1] is not None]; C = [r[2] for r in res['rows'] if r[2] is not None]
    cpos = {c[0]: j for j, c in enumerate(C)}; W = 6; win = {}
    for i in range(len(O) - W + 1):
        win.setdefault(tuple(o[1] for o in O[i:i + W]), []).append(O[i][0])
    key = {}
    for n, o in offs.items():
        if o in m: key[n] = m[o]; continue
        j = cpos.get(o)
        if j is None or j + W > len(C): continue
        hit = win.get(tuple(c[1] for c in C[j:j + W]), [])
        if len(hit) == 1: key[n] = hit[0]
    return key, res


def inversions(seq, key):
    """adjacent pairs of seq whose image keys decrease (labels with no key skipped)."""
    ks = [key[x] for x in seq if x in key]
    return sum(1 for a, b in zip(ks, ks[1:]) if a > b)


def place94(T):
    """9.4 block placement (0x10738b9f) on a `:J` walk taken just before it (main.c abort check rva 5877a); returns
    the walk after it (compare rva 5878d). Forward over the tuples, for each `jmp L`: the range runs from L to the
    first unconditional jmp or return-like tuple. If the jmp is directly followed by a label (sub-pass 0x10738c6d):
    L must lie later and the tuple before L must be a jmp or return; conditional jumps, switches and inner labels are
    carried. Otherwise the range must not contain a label, conditional jump or switch, must not end in a jump to L,
    and nothing may fall into L. The range is spliced in place of the jmp. The copy rule (blocks of 20 bytes or less
    are cloned) is not modelled: it moves no label. Traced: 2 order breaks in ~10000 labels over 14 functions."""
    T = list(T); term = lambda t: t[0] == 'j' or t == 'r'
    i = 0
    while i < len(T):
        t = T[i]
        if t[0] == 'j' and len(t) > 1 and 'L' + t[1:] in T:
            p = T.index('L' + t[1:]); nxt = i + 1 < len(T) and T[i + 1][0] == 'L'
            q = p + 1
            while q < len(T) and not (term(T[q]) or (not nxt and T[q][0] in 'cSL')): q += 1
            ok = False
            if q < len(T) and p > 0 and term(T[p - 1]) and p != i + 1:
                ok = p > i if nxt else (term(T[q]) and T[q] != t)
            if ok:
                rng = T[p:q + 1]; del T[p:q + 1]
                if p < i: i -= len(rng)
                del T[i]; T[i:i] = rng
                continue
        i += 1
    return T


HERE = os.path.dirname(os.path.abspath(__file__))
HOOKS = ['a 50b5 - [[[[M+ac380]+8]]+1c]:J', 'c 5165 - [[[[M+ac380]+8]]+1c]:J']


def label_lines(asm, func):
    """label number -> (source line, name) from a /FAsc listing (the line comment that follows the label)."""
    lab, pend, on = {}, [], False
    for l in open(asm, errors='replace'):
        if ' PROC NEAR' in l: on = func in l
        if not on: continue
        m = re.match(r'^\$(\w*?)\$(\d+):', l) or re.match(r'^\$L(\d+):', l)
        if m:
            g = m.groups(); pend.append((int(g[-1]), g[0] if len(g) > 1 else '')); continue
        m = re.match(r'^; (\d+)\s+:', l)
        if m and pend:
            for n, nm in pend: lab[n] = (int(m.group(1)), nm)
            pend = []
    return lab


def trace(unit, addr, src, tag, scratch):
    cmd = ['uv', 'run', 'python', HERE + '/vc6trace/vc6trace.py', scratch, unit, addr, '--tag', tag]
    if src: cmd += ['--src', src]
    for h in HOOKS: cmd += ['--hook', h]
    subprocess.run(cmd, capture_output=True, text=True)
    return '%s/trace/%s.log' % (scratch, tag), '%s/trace/%s.asm' % (scratch, tag)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit', nargs='?'); ap.add_argument('addr', nargs='?'); ap.add_argument('--src')
    ap.add_argument('--log', help='use an existing trace log (hooks a and c) instead of tracing')
    ap.add_argument('--asm'); ap.add_argument('--func', help='decorated name (with --log)')
    ap.add_argument('--scratch', default=os.environ.get('VC6TRACE_SCRATCH', '/home/fran6co/code/OpenSMACX/.opensmacx/work/rposim'))
    ap.add_argument('--tag', default='rposim'); ap.add_argument('--all', action='store_true', help='list every user label')
    a = ap.parse_args()
    global SPLIT_LABELS; SPLIT_LABELS = True
    if a.log:
        log, asm, func = a.log, a.asm, a.func
    else:
        sys.path.insert(0, os.path.dirname(HERE)); import fe
        unit = a.unit if a.unit.startswith(('game/', 'libs/')) else 'game/' + a.unit
        text = open(os.path.abspath(a.src) if a.src else fe.R + '/' + unit, encoding='latin-1').read()
        func = fe.ident(text, int(a.addr, 16))[0]
        os.makedirs(a.scratch, exist_ok=True)
        log, asm = trace(unit, a.addr, os.path.abspath(a.src) if a.src else None, a.tag, a.scratch)
    pre = stream(log, 'a'); post = stream(log, 'c')
    if not pre: sys.exit('no walk in %s (did the compile reach the back end?)' % log)
    B = blocks(pre)
    order = layout(B); parent = rpo.parent
    pred = [n for i in order for n in B[i]['labels']]
    if post:
        P = [int(t[1:], 16) for t in post if t[0] == 'L']; pos = {x: i for i, x in enumerate(P)}
        seq = [x for x in pred if x in pos]
        br = sum(1 for x, y in zip(seq, seq[1:]) if pos[x] > pos[y])
        print('model check against the traced order after the pass: %d labels, %d order breaks' % (len(seq), br))
    lab = label_lines(asm, func) if asm and os.path.exists(asm) else {}
    where = {n: i for i, b in enumerate(B) for n in b['labels']}
    def line_of(blk):
        for j in range(blk, -1, -1):
            for n in B[j]['labels']:
                if n in lab: return lab[n][0]
        return '?'
    obj = log[:-4] + '.obj'
    if not a.log and os.path.exists(obj):
        key, res = image_keys(obj, text, int(a.addr, 16), asm, func)
        traced = [int(t[1:], 16) for t in post if t[0] == 'L'] if post else pred
        print('labels aligned to the image %d; adjacent inversions against image order: predicted %d, traced %d '
              '(fe diff %d)' % (len(key), inversions(pred, key), inversions(traced, key), res['diff']))
        ks = [x for x in pred if x in key]; lo = int(a.addr, 16)
        nl = lambda x: next((lab[y][0] for y in pred[pred.index(x)::-1] if y in lab), '?')
        for x, y in zip(ks, ks[1:]):
            if key[x] > key[y]:
                print('  image %x (line %s) is laid before image %x (line %s)' % (lo + key[x], nl(x), lo + key[y], nl(y)))
    user = [(n, lab[n][1]) for n in pred if n in lab and re.match(r'L_[0-9a-f]{6}$', lab[n][1] or '')]
    img = sorted(user, key=lambda x: int(x[1][2:], 16))
    rank = {n: i for i, (n, _) in enumerate(img)}
    inv = sum(1 for (x, _), (y, _) in zip(user, user[1:]) if rank[x] > rank[y])
    print('user labels %d, adjacent inversions against image address order %d' % (len(user), inv))
    for k, (n, nm) in enumerate(user):
        blk = where[n]; p = parent.get(blk)
        bad = k + 1 < len(user) and rank[n] > rank[user[k + 1][0]]
        badp = k > 0 and rank[user[k - 1][0]] > rank[n]
        if not (a.all or bad or badp): continue
        kind = ''
        if p is not None:
            t = B[p]['term']
            jumped = bool(t and t[0] in 'cj' and t[1] in B[blk]['labels']) or bool(t and t[0] == 'S')
            kind = 'jump' if jumped or p + 1 != blk else 'fall'
        print('  %s line %s  first reached from line %s (%s)%s' % (nm, lab[n][0], line_of(p) if p is not None else '-', kind,
                                                               '  <- out of image order' if (bad or badp) else ''))




def dominators(n, succs, order):
    """Cooper-Harvey-Kennedy on the reachable blocks; order = reverse postorder (entry first)."""
    rpo_i = {b: i for i, b in enumerate(order)}
    preds = {b: [] for b in order}
    for b in order:
        for s in succs(b):
            if s in preds: preds[s].append(b)
    idom = {order[0]: order[0]}
    changed = True
    while changed:
        changed = False
        for b in order[1:]:
            ps = [p for p in preds[b] if p in idom]
            if not ps: continue
            new = ps[0]
            for p in ps[1:]:
                x, y = p, new
                while x != y:
                    while rpo_i[x] > rpo_i[y]: x = idom[x]
                    while rpo_i[y] > rpo_i[x]: y = idom[y]
                new = x
            if idom.get(b) != new:
                idom[b] = new; changed = True
    return idom, preds



def dfs_loops(order, succs, back):
    """VC6's loops (traced against 0x10743d11's +0x68 loop pointers): one loop per DFS back-edge target, body = the
    header plus every block at or after the header in RPO that reaches a back-edge source without passing it. Not the dominance-based
    natural loop: a header entered from several places (probe's L_59fb64) still owns the later goto sources.
    Checked on probe's 36 loops: a reducible loop (the header dominates every source) is its natural loop; an
    irreducible one is every block whose RPO number lies between the header's and the last source's."""
    reach = set(order)
    preds = {b: [] for b in order}
    for b in order:
        for x in succs(b):
            if x in preds: preds[x].append(b)
    rp = {b: i for i, b in enumerate(order)}
    L = {}
    for u, h in back:
        body = L.setdefault(h, {h}); st = [u]
        while st:
            x = st.pop()
            if x in body or x not in reach or rp[x] < rp[h]: continue
            body.add(x); st.extend(preds[x])
    idom, _ = dominators(0, succs, order)
    def dom(a, b):
        while True:
            if a == b: return True
            if b not in idom or idom[b] == b: return False
            b = idom[b]
    src = {}
    for u, h in back: src.setdefault(h, []).append(u)
    for h, us in src.items():
        if not all(dom(h, u) for u in us):     # irreducible: the RPO range from the header to the last source
            hi = max(rp[u] for u in us)
            L[h] = {x for x in order if rp[h] <= rp[x] <= hi}
    return L


def pull(order, succs, back):
    """0x107052d4 / 0x10743d11, replayed exactly on traced block lists (probe: 1 of 135 transitions differs). Loops
    are processed children first, siblings in layout order. In each, every run of non-member blocks between the
    loop's first and last member is cut out and put back after the last member, before the first later non-member
    block whose RPO number (+0x6c) is greater than the run's first block's; if there is none, right after the last
    member. (The cut leaves a new jump block in the loop; it has no number and does not change the order.)"""
    L = dfs_loops(order, succs, back)
    rp = {b: i for i, b in enumerate(order)}
    hs = sorted(L, key=lambda h: rp[h])
    par = {}
    for h in hs:
        c = [g for g in hs if g != h and h in L[g] and (L[h] < L[g] or (L[h] == L[g] and rp[g] < rp[h]))]
        par[h] = min(c, key=lambda g: (len(L[g]), -rp[g])) if c else None
    kids = {h: [] for h in hs}; roots = []
    for h in hs: (kids[par[h]] if par[h] is not None else roots).append(h)
    seq = []
    def walk(lst):
        for h in lst: walk(kids[h]); seq.append(h)
    walk(roots)
    lay = list(order) + [EXIT]             # the exit block: numbered after every other block, in no loop
    rp = dict(rp); rp[EXIT] = len(order)
    falls = pull.falls          # block -> True if it can fall through to the next block
    nid = [-1]
    def num(b): return rp[b] if b >= 0 else -1
    def key(q):
        for x in lay[q:]:
            if x >= 0: return rp[x]
        return 0
    for h in seq:
        body = L[h]
        idx = [i for i, b in enumerate(lay) if b in body]
        i, lastb = idx[0], lay[idx[-1]]
        while lay[i] != lastb:
            j = i + 1
            if lay[j] in body: i = j; continue
            k = j
            while lay[k] not in body: k += 1
            run = lay[j:k]; del lay[j:k]
            if NEW_JUMPS:
                if 'run' in NEW_JUMPS and (run[-1] < 0 or falls(run[-1])):      # the run's end loses its fall-through: a jump block follows it
                    nid[0] -= 1; jb = nid[0]; run.append(jb)
                    for g in L:
                        if run[-2] in L[g]: L[g].add(jb)
                if 'cut' in NEW_JUMPS and (lay[i] < 0 or falls(lay[i])):        # so does the loop block before the cut
                    nid[0] -= 1; jb = nid[0]; lay.insert(i + 1, jb); i += 1
                    for g in L:
                        if lay[i - 1] in L[g]: L[g].add(jb)
            le = lay.index(lastb); ins = None; d = num(run[0])
            for q in range(le + 1, len(lay)):
                if lay[q] in body: continue
                v = num(lay[q])
                if v < 0: v = key(q)
                if d < v: ins = q; break
            at = ins if ins is not None else le + 1
            lay[at:at] = run
    return [b for b in lay if b >= 0 and b != EXIT]


def layout(B, flips=()):
    """predicted block order after the flow-graph pass (reachable blocks)."""
    order, succs = rpo(B, flips=flips)
    pull.falls = lambda b: not B[b]['term'] or B[b]['term'][0] == 'c' 
    order = [b for b in order if b in rpo.parent]
    return pull(order, succs, rpo.back)


if __name__ == '__main__':
    main()
