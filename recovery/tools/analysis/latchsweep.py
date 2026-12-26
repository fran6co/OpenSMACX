#!/usr/bin/env python3
"""latchsweep.py: loop-latch census and behaviour-preserving loop rewrites (r77a, 2026-11-27).

  latchsweep.py --scan [unit ..] [--from FEALL.json] [--addr A,..] [--all] [--json F]   latch census, both sides
  latchsweep.py --sites <unit> <addr>                       the rewrites of one function (no compile)
  latchsweep.py --fn <unit> <addr> [--steps N] [--show N] [--diff-only] [--write]   greedy sweep of one function
  latchsweep.py --tree (--from FEALL.json | --census CENSUS.json) OUTDIR [--skip A,..] [--steps N] [--diff-only]
                [--all-fns]                                 every function the census flags (--all-fns: every non-exact
                                                            function with a loop), resumable OUTDIR/log.jsonl, the best
                                                            text per function in OUTDIR/<addr>.cpp

Evidence: design_workshop exact through a stepped prototype_id index (99093876e7), load_box_sprites through the
Mac's arrow counter instead of an x-bounded loop (e549d577e4: which variable counts decides the IV init order),
NetDaemon::synch's social-category latch `cmp eax,0xb0` (j*0x2c) where ours became a `dec` down-counter,
ReportWin::draw_projects' -facility IV created first in ours from the loop condition, last in the image.

Census. Both sides' natural loops (dominator back edges over rungs.blockrows blocks; one loop per header) are
paired through a true LCS of the per-block (terminator kind, call count) key (armswap's block key): an image loop
pairs with the ours loop holding most of its LCS-mapped blocks (header mapped first). Each loop's exit test (the
latch block's jcc, or for a jmp-closed loop the first body jcc that leaves the loop) is classified
  CONST:K   cmp reg, K (an index or byte offset against a constant; K kept)   REG  cmp reg, reg
  MEM       cmp reg, [m] (bound re-read)   SLOT  cmp [slot], .. (counter in memory)   PTR  cmp reg, &G (address)
  DOWN      dec/sub + jne/jg (trip-count down-counter)   UP  inc/add + jcc   TEST  test   OTHER
with the counter's stride (the compared register's step in the loop), the basic IVs (registers or slots stepped
by a constant and not otherwise written in the loop, inner loops excluded) and their init order in the
preheader (the strides in the order of their last write before the loop entry). A pair differs (`D`) in class,
constant, counter stride, IV stride multiset or init order; loops one side lacks are `IMG-ONLY` / `OURS-ONLY`.
Ours' test instruction is mapped to its source loop through a /FAsc listing (header line, else the innermost loop
whose span holds the line).

Rewrites (every `for`/`while`/`do` loop of the function's source span by default, `--diff-only` = only the source
loops of differing pairs; textual safety checks, read every keeper):
  fw        for (I; C; N) B   ->  I; while (C) { B N; }            (no `continue` in B)
  dw        for/while         ->  I; if (C) do { B N; } while (C);  (no `continue`; C is evaluated as often)
  wf        while (C) B       ->  for (; C; ) B
  ne / lt   i < K <-> i != K  only for a ++i/i++ counter from a constant A <= K, i not written in B
  hoist     i < E (E a member/subscript/global read)  ->  int lsb_N = E; .. i < lsb_N  (no calls in B, E's names
            not written in B; E typed int)
  rebound   i < n with `n = E;` the statement before the loop  ->  i < (E)   (E's names not written in B)
  ctr       for (x = B; x < E; x += S) (constants)  ->  for (lsk = 0; lsk < N; ++lsk) { x = B + lsk * S; .. }
            (d: derived), `ctrs` the stepped form `for (lsk = 0, x = B; lsk < N; ++lsk, x += S)`; x not read
            after the loop before a write (the derived form leaves x one step short)
  bnd       the reverse: for (k = 0; k < N; ++k) { x = B + k * S; ..}  ->  for (x = B; x < B + N*S; x += S)
            (k not used elsewhere in the body or after the loop)
  step      body-top `j = i * S + C;` (or `i + C`)  ->  j stepped in the for-clause (`, j += S`) from A*S + C
  derive    the reverse: `.., ++i, j += S` with init `j = J0`  ->  body-top `j = J0 + (i - A) * S;`
Count up <-> down is not generated (not provably order-independent), nor index <-> pointer walks (the element
type is not known textually; analysis/loopsweep.py's rebind rule covers `T *p = &A[i]`).

Key per variant (lexicographic): EH distance, named-call distance, |frame - image frame|, unmatched blocks (true
LCS, armswap), latch differences (differing pairs + unpaired loops), jcc/jmp/call/ret count distance, rows,
hunks; armswap's `dir` guard (a jcc-direction rise needs a higher-rung gain) and LS_ROWCAP (1.5) x rows + 20.
Greedy, `--steps` rounds (LS_MAX variants per round, default 300). Lanes FE_PFX_BASE..FE_PFX_BASE+FE_JOBS-1.
Screen only: read the site with fe.py --all, confirm with recover measure (a new block scope or local does not
move the $SG counter, but mind the count-sensitive canaries)."""
import sys, os, re, json, collections, difflib
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); T = os.path.dirname(S)
sys.path.insert(0, T); sys.path.insert(0, S)
import fe, fnsweep, sdeck, callees as CL, cmpflip as CF, rungs, tailscan
import armswap as AS
from loopscan import strip_comments, match, stmt_end, split_top

R = fe.R
MAXV = int(os.environ.get('LS_MAX', '300'))
ROWCAP = float(os.environ.get('LS_ROWCAP', '1.5'))
MINROWS = int(os.environ.get('LS_MINROWS', '0'))
REGS = ('eax', 'ebx', 'ecx', 'edx', 'esi', 'edi')
NUM = r'(-?(?:0x[0-9a-f]+|\d+))'

# ---------------------------------------------------------------- machine side


def cfg(L):
    B = rungs.blockrows(L)
    n = len(B); idx = {b['off']: i for i, b in enumerate(B)}
    succ = [[] for _ in B]
    for i, b in enumerate(B):
        if b['kind'] in ('fall', 'jcc') and i + 1 < n: succ[i].append(i + 1)
        if b['tgt'] is not None and b['tgt'] in idx: succ[i].append(idx[b['tgt']])
    has = set(j for v in succ for j in v)
    orphans = [i for i in range(1, n) if i not in has]
    for i, b in enumerate(B):
        if b['jt']: succ[i] += orphans
    pred = [[] for _ in B]
    for i, v in enumerate(succ):
        for j in v: pred[j].append(i)
    full = (1 << n) - 1; dom = [full] * n
    if n: dom[0] = 1
    ch = True
    while ch:
        ch = False
        for i in range(1, n):
            d = full
            for p in pred[i]: d &= dom[p]
            if not pred[i]: d = 0
            d |= 1 << i
            if d != dom[i]: dom[i] = d; ch = True
    # instructions per block
    offs = [b['off'] for b in B]; ins = [[] for _ in B]; k = -1
    for r in L:
        while k + 1 < n and r[0] >= offs[k + 1]: k += 1
        if k >= 0: ins[k].append(r)
    return B, succ, pred, dom, ins


def nat_loops(B, succ, pred, dom):
    heads = collections.defaultdict(set); latches = collections.defaultdict(list)
    for i, v in enumerate(succ):
        for h in v:
            if h <= i and not B[i]['jt'] and dom[i] >> h & 1:
                body = {h, i}; st = [i] if i != h else []
                while st:
                    x = st.pop()
                    for p in pred[x]:
                        if p not in body: body.add(p); st.append(p)
                heads[h] |= body; latches[h].append(i)
    return [dict(head=h, body=heads[h], latches=sorted(latches[h])) for h in sorted(heads)]


def opkind(o):
    o = o.strip()
    if o == '<r>' or re.fullmatch(r'0x[0-9a-f]{6,}', o) and 0x400000 <= int(o, 16) < 0xa00000: return '&G'
    if '[' in o:
        return 'SLOT' if re.search(r'\[e[bs]p\b', o) else ('[G]' if re.search(r'\[(<r>|0x[0-9a-f]{6,})\]', o) else 'MEM')
    if re.fullmatch(NUM, o): return 'K'
    return 'reg'


FLAGNEUTRAL = ('mov', 'lea', 'push', 'movsx', 'movzx', 'pop', 'jmp')


def classify(rows):
    """rows of the test block (ends with jcc) -> dict(cls, k, reg, text, off)"""
    mn = rows[-1][1].split()[0]; q = len(rows) - 2
    while q >= 0 and rows[q][1].split()[0] in FLAGNEUTRAL: q -= 1
    if q < 0: return dict(cls='OTHER', k=None, reg=None, text='', off=rows[-1][0], jcc=mn)
    t = rows[q][1]; pm = t.split()[0]; ops = [x.strip() for x in t.split(None, 1)[1].split(',')] if ' ' in t else []
    d = dict(text=t, off=rows[q][0], jcc=mn, k=None, reg=ops[0] if ops and ops[0] in REGS else None)
    if pm in ('dec', 'sub') and mn in ('jne', 'jg', 'jns', 'jge', 'je'): d['cls'] = 'DOWN'
    elif pm in ('inc', 'add'): d['cls'] = 'UP'
    elif pm == 'test': d['cls'] = 'TEST'
    elif pm == 'cmp' and len(ops) == 2:
        a, b = opkind(ops[0]), opkind(ops[1])
        if a == 'SLOT' or a == 'MEM' or a == '[G]': d['cls'] = 'SLOT'
        elif b == 'K': d['cls'] = 'CONST'; d['k'] = int(ops[1], 0)
        elif b == '&G': d['cls'] = 'PTR'
        elif b == 'reg': d['cls'] = 'REG'
        else: d['cls'] = 'MEM'
    else: d['cls'] = 'OTHER'
    return d


WRITERS = ('mov', 'lea', 'add', 'sub', 'inc', 'dec', 'xor', 'or', 'and', 'imul', 'shl', 'sar', 'shr', 'neg', 'not',
           'movsx', 'movzx', 'pop', 'sbb', 'adc', 'cdq', 'setl', 'setg', 'sete', 'setne', 'xchg', 'rol', 'ror')


def step_of(t):
    """an IV step instruction -> (dest, stride) or None"""
    m = re.match(r'(inc|dec) (e\w\w)$', t)
    if m: return m.group(2), 1 if m.group(1) == 'inc' else -1
    m = re.match(r'(add|sub) (e\w\w), ' + NUM + '$', t)
    if m: v = int(m.group(3), 0); return m.group(2), v if m.group(1) == 'add' else -v
    m = re.match(r'lea (e\w\w), \[(e\w\w) ([+-]) (0x[0-9a-f]+|\d+)\]$', t)
    if m and m.group(1) == m.group(2): v = int(m.group(4), 0); return m.group(1), v if m.group(3) == '+' else -v
    m = re.match(r'(add|sub|inc|dec) dword ptr (\[e[bs]p [+-] (?:0x[0-9a-f]+|\d+)\])(?:, ' + NUM + ')?$', t)
    if m:
        v = int(m.group(3), 0) if m.group(3) else 1
        return m.group(2), v if m.group(1) in ('add', 'inc') else -v
    return None


def dest_of(t):
    p = t.split(None, 1)
    if len(p) < 2 or p[0] not in WRITERS: return None
    d = p[1].split(',')[0].strip()
    d = re.sub(r'^(dword|word|byte) ptr ', '', d)
    if d in ('al', 'ah', 'ax'): d = 'eax'
    for r in REGS:
        if d in (r[1:], r[1] + 'l', r[1] + 'h'): d = r
    return d


def loop_info(L):
    B, succ, pred, dom, ins = cfg(L)
    lps = nat_loops(B, succ, pred, dom)
    for lp in lps:
        body = lp['body']
        inner = set()
        for o in lps:
            if o is not lp and o['body'] < body: inner |= o['body']
        # exit test
        tb = None
        for la in reversed(lp['latches']):
            if B[la]['kind'] == 'jcc': tb = la; break
        if tb is None:
            for k in sorted(body):
                if B[k]['kind'] == 'jcc' and any(s not in body for s in succ[k]): tb = k; break
        lp['test'] = classify(ins[tb]) if tb is not None and ins[tb] else dict(cls='NONE', k=None, reg=None, text='', off=None, jcc='')
        own = [r for k in sorted(body - inner) for r in ins[k]]
        allr = [r for k in sorted(body) for r in ins[k]]
        steps = collections.defaultdict(list); writes = collections.Counter()
        for r in own:
            s = step_of(r[1])
            if s: steps[s[0]].append(s[1])
        for r in allr:
            d = dest_of(r[1])
            if d: writes[d] += 1
        ivs = {d: v[0] for d, v in steps.items() if len(v) == 1 and writes[d] == 1}
        lp['ivs'] = ivs
        reg = lp['test'].get('reg')
        cst = [s for r in allr for s in [step_of(r[1])] if s and s[0] == reg] if reg else []
        lp['stride'] = cst[0][1] if len(cst) == 1 else None
        # preheader: the latest outside block (before the head in layout) with an edge into the loop
        ent = sorted(p for k in body for p in pred[k] if p not in body and p < lp['head'])
        order = []
        if ent:
            k = ent[-1]; win = list(ins[k])
            while len(win) < 24 and k > 0 and B[k - 1]['kind'] == 'fall' and (k - 1) not in body:
                k -= 1; win = ins[k] + win
            last = {}
            for n_, r in enumerate(win):
                d = dest_of(r[1])
                if d in ivs: last[d] = n_
            order = [ivs[d] for d, _ in sorted(last.items(), key=lambda kv: kv[1])]
        lp['init'] = order
    return B, lps


def lcs_pairs(a, b):
    """index pairs of a true LCS (difflib's matching blocks when the table would be too big)"""
    if len(a) * len(b) > 4_000_000:
        out = []
        for m in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks():
            out += [(m.a + k, m.b + k) for k in range(m.size)]
        return out
    n, m = len(a), len(b)
    D = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        Di, Dn, ai = D[i], D[i + 1], a[i]
        for j in range(m - 1, -1, -1):
            Di[j] = Dn[j + 1] + 1 if ai == b[j] else (Dn[j] if Dn[j] > Di[j + 1] else Di[j + 1])
    i = j = 0; out = []
    while i < n and j < m:
        if a[i] == b[j]: out.append((i, j)); i += 1; j += 1
        elif D[i + 1][j] >= D[i][j + 1]: i += 1
        else: j += 1
    return out


def sig(lp):
    t = lp['test']
    return '%s%s/%s%s iv[%s] init[%s]' % (t['cls'], ':%#x' % t['k'] if t['k'] is not None else '', t.get('jcc', ''),
                                         ' s%+d' % lp['stride'] if lp['stride'] is not None else '',
                                         ','.join('%+d' % v for v in sorted(lp['ivs'].values())),
                                         ','.join('%+d' % v for v in lp['init']))


def compare(LI, LO):
    """-> (pairs [(img loop, ours loop, [reasons])], img-only, ours-only, block keys)"""
    BI, li = loop_info(LI); BO, lo = loop_info(LO)
    ki = [(b['kind'], b['calls']) for b in BI]; ko = [(b['kind'], b['calls']) for b in BO]
    mp = dict(lcs_pairs(ki, ko))
    cand = []
    for x, a in enumerate(li):
        for y, b in enumerate(lo):
            sc = sum(1 for k in a['body'] if mp.get(k) in b['body'])
            if sc: cand.append((-(mp.get(a['head']) == b['head']), -sc, x, y))
    cand.sort(); ux = set(); uy = set(); pairs = []
    for _, _, x, y in cand:
        if x in ux or y in uy: continue
        ux.add(x); uy.add(y)
        a, b = li[x], lo[y]; why = []
        ta, tb = a['test'], b['test']
        if ta['cls'] != tb['cls']: why.append('cls %s/%s' % (ta['cls'], tb['cls']))
        elif ta['k'] != tb['k']: why.append('K %s/%s' % (ta['k'], tb['k']))
        if a['stride'] != b['stride'] and ta['cls'] == tb['cls']: why.append('stride %s/%s' % (a['stride'], b['stride']))
        if sorted(a['ivs'].values()) != sorted(b['ivs'].values()): why.append('ivs')
        else:
            if a['init'] != b['init'] and sorted(a['init']) == sorted(b['init']): why.append('init-order')
        pairs.append((a, b, why))
    pairs.sort(key=lambda p: p[0]['head'])
    return pairs, [a for x, a in enumerate(li) if x not in ux], [b for y, b in enumerate(lo) if y not in uy], BI, BO


def latchdist(LI, LO):
    pairs, io, oo, _, _ = compare(LI, LO)
    return sum(1 for p in pairs if p[2]) + len(io) + len(oo)


# ---------------------------------------------------------------- source side
_K = {}


def consts():
    if 'k' not in _K: _K['k'] = AS.facts()[1]
    return _K['k']


def cval(s):
    s = s.strip()
    if not s: return None
    def rep(m):
        w = m.group(0)
        if re.fullmatch(r'0x[0-9A-Fa-f]+|\d+', w): return str(int(w, 0))
        v = consts().get(w)
        if v is None: raise KeyError(w)
        return str(v)
    try:
        e = re.sub(r'\b(?:0x[0-9A-Fa-f]+|\d+|[A-Za-z_]\w*)\b[uUlL]*', rep, s)
    except KeyError:
        return None
    if not re.fullmatch(r'[\d\s+\-*()]+', e): return None
    try: return int(eval(e, {}, {}))
    except Exception: return None


def wr(v, s):
    """v written (or its address taken) in s"""
    v = re.escape(v)
    return bool(re.search(r'\b%s\s*(?:[-+*/%%&|^]|<<|>>)?=(?!=)|(?:\+\+|--)\s*%s\b|\b%s\s*(?:\+\+|--)|&\s*%s\b(?!\s*[\[(.])' % (v, v, v, v), s))


def read_first(v, s):
    """True when v is read in s before (or without) a plain assignment"""
    m = re.search(r'\b%s\b' % re.escape(v), s)
    if not m: return False
    return not re.match(r'\s*=(?!=)', s[m.end():])


def calls(s):
    return any(w not in ('if', 'for', 'while', 'switch', 'return', 'sizeof') for w in re.findall(r'\b([A-Za-z_]\w*)\s*\(', s))


def src_loops(t, clean, lo, hi):
    out = []
    for m in re.finditer(r'\b(for|while|do)\b', clean[lo:hi]):
        k = lo + m.start(); kind = m.group(1)
        if kind == 'while':   # tail of a do-while?
            q = clean[:k].rstrip()
            if q.endswith('}'):
                o = match_back(clean, len(q) - 1)
                if o is not None and re.search(r'\bdo\s*$', clean[:o]): continue
            elif q.endswith(';'):
                pass
        d = dict(kind=kind, kw=k, line=clean.count('\n', 0, k) + 1)
        if kind in ('for', 'while'):
            p0 = clean.find('(', k + len(kind))
            if p0 < 0 or clean[k + len(kind):p0].strip(): continue
            p1 = match(clean, p0, '(', ')')
            s, e = stmt_end(clean, p1 + 1)
            d.update(p0=p0, p1=p1, bs=s, be=e, end=e)
            if kind == 'for':
                parts = split_top(clean[p0 + 1:p1], ';')
                if len(parts) != 3: continue
                a = p0 + 1; b = a + len(parts[0]); c = b + 1 + len(parts[1])
                d.update(init=(a, b), cond=(b + 1, c), incr=(c + 1, p1))
            else:
                d.update(cond=(p0 + 1, p1))
        else:
            s, e = stmt_end(clean, k + 2)
            w = re.match(r'\s*while\s*\(', clean[e + 1:])
            if not w: continue
            p0 = e + 1 + w.end() - 1; p1 = match(clean, p0, '(', ')')
            sc = clean.find(';', p1)
            d.update(bs=s, be=e, p0=p0, p1=p1, cond=(p0 + 1, p1), end=sc)
        d['eline'] = clean.count('\n', 0, d['end']) + 1
        out.append(d)
    return out


def match_back(t, j):
    d = 0
    for i in range(j, -1, -1):
        if t[i] == '}': d += 1
        elif t[i] == '{':
            d -= 1
            if d == 0: return i
    return None


def seg(t, ab): return t[ab[0]:ab[1]]


def needs_wrap(clean, k):
    q = clean[:k].rstrip()
    return q.endswith(')') or re.search(r'\b(else|do)$', q) is not None


def body_parts(t, clean, lp):
    """-> (open text, inner, close text) of the loop body; an unbraced body is braced"""
    s, e = lp['bs'], lp['be']
    if clean[s] == '{': return t[s:s + 1], t[s + 1:e], t[e:e + 1]
    return '{ ', t[s:e + 1], ' }'


def cont_in(clean, s, e):
    """a `continue` that belongs to this loop (not to a nested loop)"""
    b = clean[s:e + 1]
    if 'continue' not in b: return False
    # strip nested loops' bodies
    for m in list(re.finditer(r'\b(for|while|do)\b', b))[::-1]:
        k = m.start()
        if m.group(1) in ('for', 'while'):
            p0 = b.find('(', k)
            if p0 < 0: continue
            p1 = match(b, p0, '(', ')'); x, y = stmt_end(b, p1 + 1)
        else:
            x, y = stmt_end(b, k + 2)
        if k == 0 and s == 0: continue
        b = b[:x] + ' ' * (y + 1 - x) + b[y + 1:]
    return bool(re.search(r'\bcontinue\b', b))


def counter_of(clean, lp):
    """(var, start text, step) for `for (v = A; ..; ++v)`"""
    if lp['kind'] != 'for': return None
    ini = seg(clean, lp['init']).strip(); inc = seg(clean, lp['incr']).strip()
    m = re.fullmatch(r'(?:int\s+|unsigned\s+|uint\d+_t\s+|int\d+_t\s+)?([A-Za-z_]\w*)\s*=\s*(.+)', ini, re.S)
    if not m or ',' in split_top(ini, ',')[0] and len(split_top(ini, ',')) > 1: return None
    v = m.group(1)
    if re.fullmatch(r'(\+\+\s*%s|%s\s*\+\+|%s\s*\+=\s*1)' % (v, v, v), inc): return v, m.group(2).strip(), 1
    return None


def fn_end(clean, lo, hi):
    i = clean.find('{', lo)
    return match(clean, i, '{', '}') if i >= 0 else hi


def variants_for(t, clean, lp, fstart, fend, uid):
    """[(s, e, rep, label)] rewrites of one source loop"""
    out = []; L = 'L%d' % lp['line']
    s0 = lp['kw']; e0 = lp['end']
    bo, inner, bc = body_parts(t, clean, lp)
    cin = cont_in(clean, lp['bs'], lp['be'])
    after = clean[e0 + 1:fend]
    wrap = needs_wrap(clean, s0)
    W = (lambda x: '{ ' + x + ' }') if wrap else (lambda x: x)
    if lp['kind'] == 'for':
        I, C, N = (seg(t, lp[k]).strip() for k in ('init', 'cond', 'incr'))
        Cx = C or '1'
        if not cin:
            ins = inner + ('\n' + N + ';' if N else '')
            out.append((s0, e0 + 1, W((I + '; ' if I else '') + 'while (%s) %s%s%s' % (Cx, bo, ins, bc)), 'fw@' + L))
            if C:
                out.append((s0, e0 + 1, W((I + '; ' if I else '') + 'if (%s) do %s%s%s while (%s);' % (C, bo, ins, bc, C)),
                            'dw@' + L))
        ctr = counter_of(clean, lp)
        body = clean[lp['bs']:lp['be'] + 1]
        m = re.fullmatch(r'([A-Za-z_]\w*)\s*(<|!=|<=)\s*(.+)', C, re.S) if C else None
        if ctr and m and m.group(1) == ctr[0] and not wr(ctr[0], body):
            v, A, _ = ctr; a = cval(A); k = cval(m.group(3))
            if a is not None and k is not None and a <= k and m.group(2) != '<=':
                nc = '%s %s %s' % (v, '!=' if m.group(2) == '<' else '<', m.group(3).strip())
                out.append((lp['cond'][0], lp['cond'][1], ' ' + nc, ('ne@' if m.group(2) == '<' else 'lt@') + L))
            E = m.group(3).strip()
            names = re.findall(r'[A-Za-z_]\w*', E)
            if k is None and re.search(r'->|\.|\[', E) and not calls(body) and not any(wr(n, body) for n in names):
                nv = 'lsb_%d' % uid
                rep = W('int %s = %s;\n%s' % (nv, E, t[s0:lp['cond'][0]] + ' %s %s %s' % (v, m.group(2), nv) + t[lp['cond'][1]:e0 + 1]))
                out.append((s0, e0 + 1, rep, 'hoist@' + L))
            if re.fullmatch(r'[A-Za-z_]\w*', E) and k is None:
                pm = re.search(r'\b%s\s*=\s*([^;=][^;]*);\s*$' % re.escape(E), clean[max(fstart, s0 - 400):s0])
                if pm:
                    ex = pm.group(1).strip()
                    if not any(wr(n, body) for n in re.findall(r'[A-Za-z_]\w*', ex)) and not wr(E, body) and not calls(ex):
                        out.append((lp['cond'][0], lp['cond'][1], ' %s %s (%s)' % (v, m.group(2), ex), 'rebound@' + L))
        # ctr: for (x = B; x < E; x += S) -> separate counter
        mi = re.fullmatch(r'([A-Za-z_]\w*)\s*=\s*(.+)', I, re.S) if I else None
        mn = re.fullmatch(r'([A-Za-z_]\w*)\s*\+=\s*(.+)|(\+\+\s*([A-Za-z_]\w*)|([A-Za-z_]\w*)\s*\+\+)', N, re.S) if N else None
        if mi and m and mn:
            x = mi.group(1); sv = mn.group(1) or mn.group(4) or mn.group(5); St = mn.group(2) or '1'
            b_, e_, s_ = cval(mi.group(2)), cval(m.group(3)), cval(St)
            if sv == x == m.group(1) and None not in (b_, e_, s_) and s_ > 0 and not wr(x, body) and e_ > b_ and \
                    not read_first(x, after) and (m.group(2) != '!=' or (e_ - b_) % s_ == 0) and (b_, s_) != (0, 1):
                n_ = (e_ - b_ + s_ - 1) // s_ if m.group(2) != '<=' else (e_ - b_) // s_ + 1
                k_ = 'lsk_%d' % uid; B_ = mi.group(2).strip()
                for form, lab in (('%s + %s * %s' % (B_, k_, St.strip()), 'ctr'), ('%s * %s + %s' % (k_, St.strip(), B_), 'ctrm')):
                    rep = 'for (int %s = 0; %s < %d; ++%s) %s%s = %s;%s%s' % (k_, k_, n_, k_, bo, x, form, inner, bc)
                    out.append((s0, e0 + 1, W(rep), lab + '@' + L))
                rep = 'int %s;\nfor (%s = 0, %s = %s; %s < %d; ++%s, %s) %s' % (k_, k_, x, B_, k_, n_, k_, N, t[lp['bs']:lp['be'] + 1])
                out.append((s0, e0 + 1, '{ ' + rep + ' }', 'ctrs@' + L))
        # bnd: for (k = 0; k < N; ++k) { x = B + k * S; ...}
        if ctr and m and m.group(2) == '<' and clean[lp['bs']] == '{':
            k, A, _ = ctr
            fm = re.match(r'\s*([A-Za-z_]\w*)\s*=\s*([^;]*);', clean[lp['bs'] + 1:])
            if fm and cval(A) == 0:
                x, ex = fm.group(1), fm.group(2)
                pm = re.fullmatch(r'\s*(.+?)\s*\+\s*%s\s*\*\s*(.+?)\s*|\s*%s\s*\*\s*(.+?)\s*\+\s*(.+?)\s*' % (k, k), ex)
                rest = clean[lp['bs'] + 1 + fm.end():lp['be']]
                if pm and x != k:
                    B_, St = (pm.group(1), pm.group(2)) if pm.group(1) else (pm.group(4), pm.group(3))
                    b_, s_, n_ = cval(B_), cval(St), cval(m.group(3))
                    if None not in (b_, s_, n_) and s_ > 0 and not re.search(r'\b%s\b' % k, rest) and not read_first(k, after) \
                            and not wr(x, rest):
                        rep = 'for (%s = %s; %s < %d; %s += %s) {%s}' % (x, B_.strip(), x, b_ + n_ * s_, x, St.strip(),
                                                                      t[lp['bs'] + 1 + fm.end():lp['be']])
                        out.append((s0, e0 + 1, W(rep), 'bnd@' + L))
        # step: body-top `j = i * S + C;` -> stepped in the clause
        if ctr and clean[lp['bs']] == '{':
            i_, A, _ = ctr
            fm = re.match(r'\s*([A-Za-z_]\w*)\s*=\s*([^;]*);', clean[lp['bs'] + 1:])
            if fm:
                j, ex = fm.group(1), fm.group(2).strip()
                pm = re.fullmatch(r'%s(?:\s*\*\s*(\w+))?(?:\s*([+-])\s*(\w+))?' % i_, ex)
                rest = clean[lp['bs'] + 1 + fm.end():lp['be']]
                if pm and j != i_ and not wr(j, rest) and not read_first(j, after):
                    St = pm.group(1) or '1'; Cc = (pm.group(2) or '+') + ' ' + (pm.group(3) or '0')
                    j0 = '(%s) * %s %s' % (A, St, Cc) if St != '1' else '%s %s' % (A, Cc)
                    if cval(j0) is not None: j0 = str(cval(j0))
                    inc = ('++%s' % j) if St == '1' else '%s += %s' % (j, St)
                    rep = (t[s0:lp['init'][1]].rstrip() + ', %s = %s;' % (j, j0) + t[lp['cond'][0]:lp['incr'][1]].rstrip() +
                           ', %s' % inc + t[lp['incr'][1]:lp['bs'] + 1] + t[lp['bs'] + 1 + fm.end():lp['be'] + 1])
                    out.append((s0, e0 + 1, rep, 'step@' + L))
        # derive: `.., ++i, j += S` -> body-top j = J0 + (i - A) * S
        ini = split_top(seg(clean, lp['init']), ','); inc = split_top(seg(clean, lp['incr']), ',')
        if len(ini) == 2 and len(inc) == 2 and clean[lp['bs']] == '{':
            m1 = re.fullmatch(r'\s*([A-Za-z_]\w*)\s*=\s*(.+?)\s*', ini[0], re.S); m2 = re.fullmatch(r'\s*([A-Za-z_]\w*)\s*=\s*(.+?)\s*', ini[1], re.S)
            st = {}
            for x in inc:
                q = re.fullmatch(r'\s*(?:\+\+\s*(\w+)|(\w+)\s*\+\+|(\w+)\s*\+=\s*(\w+))\s*', x)
                if q: st[q.group(1) or q.group(2) or q.group(3)] = q.group(4) or '1'
            if m1 and m2 and set(st) == {m1.group(1), m2.group(1)} and st[m1.group(1)] == '1':
                i_, A, j, J0, Sj = m1.group(1), m1.group(2), m2.group(1), m2.group(2), st[m2.group(1)]
                body = clean[lp['bs']:lp['be'] + 1]
                if not wr(j, body) and not wr(i_, body) and not read_first(j, after) and not calls(J0):
                    off = '%s' % i_ if cval(A) == 0 else '(%s - %s)' % (i_, A)
                    ex = '%s + %s' % (J0, off) if Sj == '1' else '%s + %s * %s' % (J0, off, Sj)
                    incs = [x.strip() for x in inc if not re.search(r'\b%s\b' % j, x)]
                    rep = 'for (%s = %s; %s; %s) {\n%s = %s;%s}' % (i_, A, seg(t, lp['cond']).strip(), incs[0], j, ex,
                                                                   t[lp['bs'] + 1:lp['be']])
                    out.append((s0, e0 + 1, W(rep), 'derive@' + L))
    elif lp['kind'] == 'while':
        C = seg(t, lp['cond']).strip()
        out.append((s0, lp['p1'] + 1, 'for (; %s; )' % C, 'wf@' + L))
        if not cin and C not in ('1', 'true', 'TRUE'):
            out.append((s0, e0 + 1, W('if (%s) do %s%s%s while (%s);' % (C, bo, inner, bc, C)), 'dw@' + L))
    return out


def fn_span(t, addr):
    lo, hi, ilo, ihi = fnsweep.span(t, addr)
    return lo, hi, ilo, ihi


def variants(t, addr, lines=None, uid0=0):
    clean = strip_comments(t)
    lo, hi, _, _ = fn_span(t, addr)
    fb = clean.find('{', clean.find('\n', lo))
    fend = match(clean, fb, '{', '}')
    lps = src_loops(t, clean, fb, fend)
    out = []
    for n, lp in enumerate(lps):
        if lines is not None and lp['line'] not in lines: continue
        try:
            out += variants_for(t, clean, lp, fb, fend, uid0 + n)
        except Exception:
            pass
    return out, lps


def src_loop_of(lps, line):
    """the source loop of a listing line: the loop whose header is that line, else the innermost holding it"""
    hd = [lp for lp in lps if lp['line'] == line]
    if hd: return hd[-1]
    inn = [lp for lp in lps if lp['line'] <= line <= lp['eline']]
    return max(inn, key=lambda lp: lp['line']) if inn else None


# ---------------------------------------------------------------- evaluation
def evaluate(unit, addr, lo, hi, text, pfx):
    """(eh, named, frame, blocks, latch, count, rows, hunks, dir) or None"""
    path = '%s/ls%s.cpp' % (sdeck.SCR, pfx); open(path, 'w', encoding='latin-1').write(text)
    c, err = fe.compile_unit('src/' + unit, path, str(pfx))
    if c is None: return None
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return None
    sym, _, _ = fe.ident(text, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    img = fe.imgbytes(lo, hi)
    jm = lambda code, base: [i.mnemonic for i in fe.md.disasm(code, base) if i.mnemonic[0] == 'j' or i.mnemonic in ('call', 'ret')]
    b = jm(sec.data, 0); a = jm(img, lo)
    ca = collections.Counter(sdeck.toks(a)); cb = collections.Counter(sdeck.toks(b))
    cnt = sum(abs(ca[k] - cb[k]) for k in set(ca) | set(cb))
    h = sum(1 for op in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if op[0] != 'equal')
    da = collections.Counter(AS.jccs(img, lo)); db = collections.Counter(AS.jccs(sec.data, 0))
    dird = sum(abs(da[k] - db[k]) for k in set(da) | set(db))
    LI = fe.imgdis(lo, hi)
    LO = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    blk = AS.unmatched(AS.blocks(LI), AS.blocks(LO))
    lat = latchdist(LI, LO)
    d = CL.diff(c, text, addr); named = None
    if d: ci, co = d; named = sum(((ci - co) + (co - ci)).values())
    return (sdeck.ehdist(lo, c, sym), named, abs(CF.frame(sec.data) - CF.frame(img)), blk, lat, cnt, r['diff'], h, dird)


def nk(k): return tuple(-1 if x is None else x for x in k)


def better(a, b):
    if a is None: return False
    if b is None: return True
    if a[8] > b[8] and nk(a[:6]) >= nk(b[:6]): return False
    if a[6] > b[6] * ROWCAP + 20: return False
    if a[:6] == b[:6] and a[6] != b[6]: return a[6] < b[6] - MINROWS
    return nk(a[:8]) < nk(b[:8])


# ---------------------------------------------------------------- census
def census_fn(unit, addr, text, c, cod):
    r = fe.evaluate(c, text, addr)
    if 'error' in r: return dict(unit=unit, addr='%08X' % addr, error=r['error'])
    sym, lo, hi = fe.ident(text, addr); s = c.function(sym); sec = c.sections[s.section - 1]
    LI = fe.imgdis(lo, hi); LO = fe.dis(sec.data, 0, sec.relocations, selfsec=s.section, syms=c.symbols)
    pairs, io, oo, BI, BO = compare(LI, LO)
    lmap = tailscan.lines_of(cod, sym, os.path.basename(unit).lower()) if cod else {}
    def line(lp):
        o = lp['test'].get('off')
        x = lmap.get(o, '') if o is not None else ''
        return x
    res = dict(unit=unit, addr='%08X' % addr, sym=sym, diff=r['diff'], exact=r['exact'])
    rows = []
    for a, b, why in pairs:
        rows.append(dict(img='%x' % (lo + BI[a['head']]['off']), img_sig=sig(a), ours_sig=sig(b),
                         ours_line=line(b), why=why, img_test=a['test']['text'], ours_test=b['test']['text']))
    res['pairs'] = rows
    res['img_only'] = [dict(img='%x' % (lo + BI[a['head']]['off']), sig=sig(a)) for a in io]
    res['ours_only'] = [dict(ours='+%x' % BO[b['head']]['off'], sig=sig(b), line=line(b)) for b in oo]
    res['ndiff'] = sum(1 for x in rows if x['why']) + len(io) + len(oo)
    return res


def census(work, lanes):
    """work: [(unit, [addr])] -> rows"""
    out = []
    if work: fe.compile_cmd(work[0][0]); consts()   # warm the shared caches serially

    def lane(j):
        o = []
        for k in range(j, len(work), len(lanes)):
            u, ad = work[k]; t = open(R + '/' + u, encoding='latin-1').read()
            c, cod = tailscan.compile_listing(u, R + '/' + u, lanes[j])
            if c is None: o.append(dict(unit=u, error='COMPILE FAIL')); continue
            for a in ad:
                try: o.append(census_fn(u, a, t, c, cod))
                except Exception as e: o.append(dict(unit=u, addr='%08X' % a, error=repr(e)[:200]))
        return o
    with ThreadPoolExecutor(len(lanes)) as ex:
        for o in ex.map(lane, range(len(lanes))): out += o
    return out


def show_census(x):
    if 'error' in x: return ['ERR %s %s %s' % (x.get('addr'), x['unit'], x['error'])]
    if not x['ndiff']: return []
    l = ['%s %-40s %-24s diff %4d  latch-diffs %d' % (x['addr'], x['sym'][:40], x['unit'][4:], x['diff'], x['ndiff'])]
    for p in x['pairs']:
        if p['why']:
            l.append('    D %s %-9s img %-40s | ours %-40s  %s  [%s | %s]' % (p['img'], p['ours_line'], p['img_sig'], p['ours_sig'],
                                                                            ','.join(p['why']), p['img_test'], p['ours_test']))
    for p in x['img_only']: l.append('    IMG-ONLY %s %s' % (p['img'], p['sig']))
    for p in x['ours_only']: l.append('    OURS-ONLY %s %s %s' % (p['ours'], p['line'], p['sig']))
    return l


# ---------------------------------------------------------------- sweep
def diff_lines(unit, addr, text, pfx):
    """source lines of ours' differing loops (header lines of their source loops)"""
    c, cod = tailscan.compile_listing(unit, R + '/' + unit if text is None else _tmp(text, pfx), pfx)
    if c is None: return None
    x = census_fn(unit, addr, text, c, cod)
    if 'error' in x: return None
    ls = set()
    for p in x['pairs']:
        if p['why'] and re.fullmatch(r'L\d+', p['ours_line'] or ''): ls.add(int(p['ours_line'][1:]))
    for p in x['ours_only']:
        if re.fullmatch(r'L\d+', p['line'] or ''): ls.add(int(p['line'][1:]))
    return ls


def _tmp(text, pfx):
    p = '%s/lsl%s.cpp' % (sdeck.SCR, pfx); open(p, 'w', encoding='latin-1').write(text); return p


def sweep_fn(unit, addr, lanes, steps=3, show=0, all_loops=True):
    a = int(addr, 16); path = R + '/' + unit
    t = open(path, encoding='latin-1').read()
    _, _, ilo, ihi = fnsweep.span(t, a)
    u = unit[4:]
    B = evaluate(u, a, ilo, ihi, t, lanes[0])
    rec = dict(fn=[unit, addr], base=B, steps=[], tried=0)
    if B is None: return rec, t
    tried = 0; seen = set()
    for step in range(steps):
        lines = None
        if not all_loops:
            dl = diff_lines(unit, a, t, lanes[0])
            if not dl: break
            clean = strip_comments(t); lps = variants(t, a)[1]
            lines = {lp['line'] for l_ in dl for lp in [src_loop_of(lps, l_)] if lp}
        vs, _ = variants(t, a, lines, uid0=100 * step)
        vs = [v for v in vs if (v[3].split('@')[0], t[v[0]:v[1]]) not in seen][:MAXV]
        if step == 0: rec['n1'] = len(vs)
        if not vs: break
        res = [None] * len(vs)

        def lane(j):
            for k in range(j, len(vs), len(lanes)):
                s, e, rep, _ = vs[k]
                res[k] = evaluate(u, a, ilo, ihi, t[:s] + rep + t[e:], lanes[j])
        with ThreadPoolExecutor(len(lanes)) as ex: list(ex.map(lane, range(len(lanes))))
        tried += len(vs)
        if show:
            order = sorted(range(len(vs)), key=lambda k: (res[k] is None, nk(res[k]) if res[k] else ()))
            print('step', step, 'base', B, 'variants', len(vs))
            for k in order[:show]: print('  ', res[k], vs[k][3])
        best = None
        for k, r in enumerate(res):
            if better(r, B) and (best is None or better(r, res[best])): best = k
        rec.setdefault('exact', []).extend(vs[k][3] for k, r in enumerate(res) if r and r[6] == 0)
        if best is None: break
        s, e, rep, lab = vs[best]
        seen.add((lab.split('@')[0], rep))   # never undo a step with its inverse rewrite on the same text
        rec['steps'].append(dict(label=lab, base=B, key=res[best]))
        if show: print('STEP', step, lab, B, '->', res[best], flush=True)
        t = t[:s] + rep + t[e:]; B = res[best]
    rec['tried'] = tried; rec['final'] = B
    return rec, t


def nonexact(path):
    w = collections.defaultdict(list)
    for x in json.load(open(path)):
        if not x['exact'] and x['diff'] > 0 and x['addr'] != '?' and not x.get('claimed'): w[x['unit']].append(int(x['addr'], 16))
    return sorted(w.items())


def main():
    a = sys.argv[1:]
    opt = lambda k, d=None: a[a.index(k) + 1] if k in a else d
    norm = lambda u: u if u.startswith(('game/', 'libs/')) else 'game/' + u
    steps = int(opt('--steps', '3')); lanes = CF.lanes_env()
    if '--sites' in a:
        i = a.index('--sites'); unit, addr = norm(a[i + 1]), int(a[i + 2], 16)
        t = open(R + '/' + unit, encoding='latin-1').read()
        vs, lps = variants(t, addr)
        print('loops', len(lps), 'variants', len(vs))
        for s, e, rep, lab in vs: print('%-14s %s' % (lab, ' '.join(rep.split())[:220]))
        return
    if '--fn' in a:
        i = a.index('--fn'); unit, addr = norm(a[i + 1]), a[i + 2]
        rec, text = sweep_fn(unit, addr, lanes, steps=steps, show=int(opt('--show', '10')), all_loops='--diff-only' not in a)
        print(json.dumps({k: v for k, v in rec.items() if k != 'steps'}))
        for s_ in rec['steps']: print('  step', s_['label'], s_['base'], '->', s_['key'])
        if '--write' in a and rec['steps']: open(R + '/' + unit, 'w', encoding='latin-1').write(text)
        return
    if '--scan' in a:
        units = [norm(x) for x in a[a.index('--scan') + 1:] if not x.startswith('--') and x not in (opt('--from'), opt('--json'), opt('--addr'))]
        if opt('--from'): work = nonexact(opt('--from'))
        else:
            work = []
            for u in units:
                t = open(R + '/' + u, encoding='latin-1').read()
                ad = [int(m.group(1), 16) for m in re.finditer(r'// ORIGINAL: (0x[0-9A-F]{8}) \S+ 0x[0-9A-Fa-f]+-0x[0-9A-Fa-f]+([^\n]*)', t)
                      if '--all' in a or 'BYTE_EXACT' not in m.group(2)]
                work.append((u, ad))
        if units and opt('--from'): work = [w for w in work if w[0] in units]
        if opt('--addr'):
            want = {int(x, 16) for x in opt('--addr').split(',')}
            work = [(u, [x for x in ad if x in want]) for u, ad in work]
            if not any(ad for _, ad in work) and units:
                work = [(units[0], sorted(want))]
            work = [w for w in work if w[1]]
        rows = census(work, lanes)
        rows.sort(key=lambda x: (-x.get('ndiff', 0), x.get('diff', 0)))
        for x in rows:
            for l in show_census(x): print(l)
        ok = [x for x in rows if 'error' not in x]
        tally = collections.Counter(w.split()[0] for x in ok for p in x['pairs'] for w in p['why'])
        print('functions', len(ok), 'with latch differences', sum(1 for x in ok if x['ndiff']),
              'pairs', sum(len(x['pairs']) for x in ok), 'differing', sum(1 for x in ok for p in x['pairs'] if p['why']),
              'img-only', sum(len(x['img_only']) for x in ok), 'ours-only', sum(len(x['ours_only']) for x in ok),
              ' '.join('%s=%d' % kv for kv in sorted(tally.items())), 'errors', len(rows) - len(ok))
        if opt('--json'): json.dump(rows, open(opt('--json'), 'w'), indent=0)
        return
    if '--tree' in a:
        skip = set(x.upper().replace('0X', '') for x in (opt('--skip', '') or '').split(',') if x)
        outd = a[a.index('--tree') + 1] if a[a.index('--tree') + 1] != '--from' else a[-1]
        outd = [x for x in a if not x.startswith('--') and x not in (opt('--from'), opt('--skip'), opt('--steps'), opt('--census'))][-1]
        rows = json.load(open(opt('--census'))) if opt('--census') else census(nonexact(opt('--from')), lanes)
        work = sorted(((x['diff'], x['unit'], '0x' + x['addr']) for x in rows
                       if 'error' not in x and (x['ndiff'] or '--all-fns' in a and x['pairs'])))
        os.makedirs(outd, exist_ok=True)
        logp = outd + '/log.jsonl'; done = set()
        if os.path.exists(logp):
            for l in open(logp): done.add(tuple(json.loads(l)['fn']))
        for _, unit, addr in work:
            if (unit, addr) in done or addr.upper().replace('0X', '') in skip: continue
            try:
                rec, text = sweep_fn(unit, addr, lanes, steps=steps, all_loops='--diff-only' not in a)
            except Exception as e:
                import traceback; traceback.print_exc()
                rec, text = dict(fn=[unit, addr], error=repr(e)[:300]), None
            if rec.get('steps'): open('%s/%s.cpp' % (outd, addr), 'w', encoding='latin-1').write(text)
            print(unit, addr, 'variants', rec.get('n1'), 'tried', rec.get('tried'), rec.get('base'), '->', rec.get('final'),
                  [s['label'] for s in rec.get('steps', [])], 'EXACT' if rec.get('exact') else '', flush=True)
            open(logp, 'a').write(json.dumps(rec) + '\n')
        return
    print(__doc__)


if __name__ == '__main__':
    main()
