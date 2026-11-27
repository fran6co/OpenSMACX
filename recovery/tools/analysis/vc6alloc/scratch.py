#!/usr/bin/env python3
"""scratch.py CORPUS [--split train|test|all] [--model NAME] [-v N] [--dump CLASS] [--only 0xADDR,..]
VC6 scratch-register (eax/ecx/edx) model over a corpus (corpus.py), scored on the fe-exact functions.

Values are the scratch webs of the listing (reaching definitions over the CFG, candset.Code), with the
implicit operands made exact (call results and clobbers, thiscall receivers, return values, cdq/idiv/one-operand
mul, shift counts, string instructions). Each web is

  fixed   precoloured: holds a call result, a receiver, the return value, a cdq/idiv/mul/shift/rep operand;
          it keeps its register and is never predicted
  p1      pass 1 (MATCHING_GUIDE 3.2 S1 "Two passes"): used twice or more, tested against zero, the second
          operand of a compare, or defined on two paths; lowest free register over its live range
  cur     pass 2: the round-robin cursor (eax -> ecx -> edx after the last cursor value)

Scoring is local: every earlier decision is replaced by the listing's, so each value is predicted from the
actual registers of the values that come before it in the model's order (the same as cursorsim's
resynchronisation). A value is `forced` when only one register is free for it; accuracy is reported on all
values and on the free choices. Classes (--dump CLASS prints failing samples): the value class (p1:multi,
p1:zt, p1:cmp2, p1:phi, cur) crossed with a context tag.

Models (--model, comma list compared side by side): see MODELS below. `base` is the documented two-pass model
(3.2 S1) on CFG webs; `v3` (default) adds the rules measured in r83e: the left register operand of any cmp/test
and a value live into another block are pass 1, pass 1 is served most-used first, and cursor values consumed by
a push in their block are served in push order. Fixed also: registers live at entry (this in ecx) are precoloured.

    uv run python scratch.py CORPUS --split test --model base,v3     # per-class accuracy
    uv run python scratchlead.py CORPUS --json leads.json > leads.txt  # non-exact functions: first scratch divergence"""
import sys, os, re, pickle, argparse, collections, zlib
from multiprocessing import Pool
H = os.path.dirname(os.path.abspath(__file__))
A = os.path.dirname(H)
sys.path.insert(0, os.path.dirname(A))
sys.path.insert(0, A)
import fe
import candset

SCR = ('eax', 'ecx', 'edx')
ALIAS = candset.ALIAS
SHIFT = re.compile(r'(shl|shr|sar|sal|rol|ror|shld|shrd) .*, cl$')
STR = re.compile(r'^(rep[a-z]* )?(movs|stos|lods|scas|cmps)[bwd]?\b')
TIED = ('add', 'sub', 'adc', 'sbb', 'and', 'or', 'xor', 'inc', 'dec', 'neg', 'not', 'shl', 'shr', 'sar', 'sal', 'rol',
        'ror', 'imul')


def held_out(unit):
    return zlib.crc32(unit.encode()) % 5 == 0


def returns_value(sym):
    """from the decorated name: False when the return type is void"""
    if sym.startswith('??1') or sym.startswith('_'):
        return sym.startswith('??_') or not sym.startswith('??1')
    m = re.search(r'@@(?:[A-Z]{2}[A-Z]|Y[AGI])(.)', sym)
    if sym.startswith('??0'):
        return True
    if not m:
        return True
    return m.group(1) != 'X'


def rw_of(code, sym):
    """per register: list of (reads, writes, fixed-read, fixed-write) per instruction"""
    n = len(code.ins)
    ret = returns_value(sym)
    out = {}
    texts = [t for (o, t, g) in code.ins]
    for r in SCR:
        al = ALIAS[r]
        pat = re.compile(r'\b(%s)\b' % '|'.join(al))
        rows = []
        for i, t in enumerate(texts):
            if i in code.skip:
                rows.append((False, False, False, False))
                continue
            mn = candset.mnem(t)
            rd, wr = candset.reads_writes(t, r)
            frd = fwr = False
            os_ = candset.ops(t)
            if mn == 'call':
                wr, fwr = True, r == 'eax'
            elif mn in ('imul', 'mul') and len(os_) == 1:
                if r == 'eax':
                    rd, wr, frd, fwr = True, True, True, True
                elif r == 'edx':
                    wr, fwr = True, True
                if pat.search(t):
                    rd, frd = True, True
            elif mn in ('idiv', 'div', 'cdq'):
                if r in ('eax', 'edx'):
                    frd = rd
                    fwr = wr
            elif SHIFT.match(t) and r == 'ecx':
                frd = True
            elif STR.match(t):
                frd, fwr = rd, wr
            elif mn == 'ret' and r == 'eax' and ret:
                rd, frd = True, True
            elif mn in ('in', 'out'):
                frd, fwr = rd, wr
            rows.append((rd, wr, frd, fwr))
        # thiscall receiver: the call reads ecx when the reaching ecx definition (same block, backwards) is a pure
        # write with no read of ecx between it and the call
        for i, t in enumerate(texts):
            if r != 'ecx' or candset.mnem(t) != 'call':
                continue
            j = i - 1
            while j >= 0 and code.bof[j] == code.bof[i]:
                rd, wr, _, _ = rows[j]
                if rd:
                    break
                if wr:
                    if candset.mnem(texts[j]) in candset.PURE or re.match(r'xor ecx, ecx', texts[j]):
                        rows[i] = (True, True, True, False)
                    break
                j -= 1
        out[r] = rows
    return out


def webs(code, r, rows, opt={}):
    """candset.Code.webs over the given rw rows; each web gets defs, uses, live-in and live-out points, fixed flag"""
    n = len(code.ins)
    defs = [i for i in range(n) if rows[i][1]]
    did = {d: k for k, d in enumerate(defs)}
    IN = [0] * n
    OUT = [0] * n
    work = list(range(n))
    inq = [True] * n
    while work:
        i = work.pop()
        inq[i] = False
        x = 0
        for p in code.ipred[i]:
            x |= OUT[p]
        IN[i] = x
        o = (1 << did[i]) if rows[i][1] else x
        if o != OUT[i]:
            OUT[i] = o
            for s in code.isucc[i]:
                if not inq[s]:
                    inq[s] = True
                    work.append(s)
    parent = list(range(len(defs)))

    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    usesof = {}
    entryfix = set()  # webs reading a register value live at entry (this in ecx, a register argument)
    for i in range(n):
        rd, wr = rows[i][0], rows[i][1]
        if rd:
            ds = [k for k in range(len(defs)) if IN[i] >> k & 1]
            mn_ = candset.mnem(code.ins[i][1])
            tied = wr and not rows[i][3] and mn_ not in candset.PURE and mn_ != 'call'
            if opt.get('reuse') and wr and mn_ in ('mov', 'lea', 'movzx', 'movsx'):
                tied = True  # `mov r,[r+4]`, `lea r,[r+r*8]`: the result reuses its dying base (no new value)
            entry = not ds
            if tied:
                ds.append(did[i])
            if entry and ds:
                entryfix.add(ds[0])
            for k in ds[1:]:
                parent[find(k)] = find(ds[0])
            if ds:
                usesof[i] = ds
    LIN = [False] * n
    ch = True
    while ch:
        ch = False
        for i in range(n - 1, -1, -1):
            lo = any(LIN[s] for s in code.isucc[i])
            li = rows[i][0] or (lo and not rows[i][1])
            if li != LIN[i]:
                LIN[i] = li
                ch = True
    G = collections.defaultdict(lambda: dict(reg=r, defs=[], uses=[], livein=set(), liveout=set(), fixed=False))
    for k, d in enumerate(defs):
        g = G[find(k)]
        g['defs'].append(d)
        if rows[d][3] or k in entryfix:
            g['fixed'] = True
    for i, ds in usesof.items():
        g = G[find(ds[0])]
        g['uses'].append(i)
        if rows[i][2]:
            g['fixed'] = True
    for i in range(n):
        if LIN[i] and IN[i]:
            ks = [k for k in range(len(defs)) if IN[i] >> k & 1]
            G[find(ks[0])]['livein'].add(i)
    out = []
    for g in G.values():
        if not g['uses']:
            continue
        for i in g['livein']:
            for p in code.ipred[i]:
                g['liveout'].add(p)
        # liveout at a predecessor counts only if that predecessor is inside the web's range (def or live-in)
        g['liveout'] = {p for p in g['liveout'] if p in g['livein'] or p in g['defs']}
        g['defs'].sort()
        g['uses'].sort()
        # occupancy: live-out points and the last uses (a register read at an instruction is not free for a
        # value that instruction defines)
        g['occ'] = g['liveout'] | set(g['uses'])
        out.append(g)
    return out


def classify(code, w, opt={}):
    """value class of a non-fixed web"""
    texts = [t for (o, t, g) in code.ins]
    r = w['reg']
    selfread = lambda d: re.search(r'\b(%s)\b' % '|'.join(ALIAS[r]), texts[d].split(',', 1)[1] if ',' in texts[d] else '')
    pure_defs = [d for d in w['defs'] if (candset.mnem(texts[d]) in candset.PURE and not selfread(d)) or re.match(r'(xor|sub) (e[acd]x), \2$', texts[d])]
    consum = []
    zt = cmp2 = cmp1 = False
    al = ALIAS[r]
    for u in w['uses']:
        t = texts[u]
        mn = candset.mnem(t)
        os_ = candset.ops(t)
        if u in w['defs'] and mn in TIED and os_ and re.fullmatch('|'.join(al), os_[0]):
            continue  # tied update continues the value
        consum.append(u)
        if (mn in ('test', 'or') and len(os_) == 2 and os_[0] == os_[1] and os_[0] in al) or \
                (mn == 'cmp' and len(os_) == 2 and os_[0] in al and os_[1] == '0') or \
                (mn == 'test' and os_ and os_[0] in al and re.fullmatch(r'-?(0x[0-9a-f]+|\d+)', os_[1] if len(os_) > 1 else '')):
            zt = True
        if mn == 'cmp' and len(os_) == 2 and os_[1] in al and not re.search(r'\b(%s)\b' % '|'.join(al), os_[0]):
            cmp2 = True
        if mn in ('cmp', 'test') and len(os_) == 2 and os_[0] in al:
            cmp1 = True
    w['nuse'] = len(consum)
    lead = getattr(code, 'leadset', None)
    if lead is None:
        lead = code.leadset = set(code.starts)
    xblock = any(i in lead for i in w['livein'] if i not in w['defs'])
    if opt.get('v2'):
        if len(pure_defs) >= 2:
            return 'p1:phi'
        if len(consum) >= 2:
            return 'p1:multi'
        if xblock and opt.get('xb', 1):
            return 'p1:xblock'
        if zt or (cmp1 and opt.get('c1', 1)):
            return 'p1:cmp1'
        if cmp2 and opt.get('c2', 0):
            return 'p1:cmp2'
        return 'cur'
    if len(pure_defs) >= 2:
        return 'p1:phi'
    if len(consum) >= 2:
        return 'p1:multi'
    if zt:
        return 'p1:zt'
    if cmp2:
        return 'p1:cmp2'
    return 'cur'


def interfere(a, b, opt={}):
    if opt.get('dieuse'):
        return bool(a['occ'] & b['occ'])
    return bool(a['liveout'] & b['liveout'])


def context(code, w):
    """context tags of a value (for the error tables)"""
    texts = [t for (o, t, g) in code.ins]
    d = w['defs'][0]
    t = texts[d]
    tags = []
    mn = candset.mnem(t)
    if mn == 'lea':
        tags.append('lea')
    elif mn in ('movzx', 'movsx') or (mn == 'xor' and d + 1 < len(texts) and re.match(r'mov [acd]l', texts[d + 1])):
        tags.append('ext')
    elif re.match(r'(xor|sub) (e[acd]x), \2$', t):
        tags.append('zero')
    elif re.match(r'mov e[acd]x, (-?0x[0-9a-f]+|\d+)$', t):
        tags.append('imm')
    elif re.match(r'mov e[acd]x, (e[a-d]x|e[sd]i|ebp|esp)$', t):
        tags.append('copy')
    elif mn == 'mov':
        tags.append('load')
    else:
        tags.append(mn)
    # first consuming use
    u = w['uses'][0] if w['uses'] else d
    if candset.mnem(texts[u]) == 'push':
        tags.append('arg')
    elif candset.mnem(texts[u]) == 'call':
        tags.append('recv')
    return ':'.join(tags)


MODELS = {
    # name: dict of switches
    'base': dict(),
    'reuse': dict(reuse=1),
    'dieuse': dict(dieuse=1),
    'rd': dict(reuse=1, dieuse=1),
    'line': dict(line=1),
    'curlow': dict(cursel='low'),
    'onepass': dict(onepass=1),
    'v2': dict(v2=1),
    'v2noxb': dict(v2=1, xb=0),
    'v2noc1': dict(v2=1, c1=0),
    'v2c2': dict(v2=1, c2=1),
    'v2r': dict(v2=1, c2=1, reuse=1),
    'lastall': dict(v2=1, c2=1, last='all'),
    'kuse': dict(v2=1, c2=1, curkey='use'),
    'karg': dict(v2=1, c2=1, curkey='arguse'),
    'kst': dict(v2=1, c2=1, curkey='arguse', store=1),
    'v3': dict(v2=1, c2=1, curkey='arguse', p1order='uses'),
    'v3c': dict(v2=1, curkey='arguse', p1order='uses'),
    'kab': dict(v2=1, c2=1, curkey='arguse', argbusy=1),
    'kblk': dict(v2=1, c2=1, curkey='blockuse'),
    'lastfix': dict(v2=1, c2=1, last='allfixed'),
    'lastcurfix': dict(v2=1, c2=1, last='curfixed'),
    'v2rc': dict(v2=1, reuse=1),
    'ztcur': dict(tocur=('p1:zt',)),
    'cmp2cur': dict(tocur=('p1:cmp2',)),
    'phicur': dict(tocur=('p1:phi',)),
    'p1uses': dict(p1order='uses'),
    'p1len': dict(p1order='len'),
    'p1short': dict(p1order='short'),
    'curlru': dict(cursel='lru'),
    'p1lru': dict(p1sel='lru'),
    'lru': dict(cursel='lru', p1sel='lru'),
    'mru': dict(cursel='mru', p1sel='mru'),
    'rline': dict(reuse=1, line=1),
}


def predict(code, ws, model):
    opt = model
    """-> list of (web, predicted, nfree, order position) for p1 and cur webs, local (resynchronised) scoring"""
    fixed = [w for w in ws if w['fixed']]
    p1 = [w for w in ws if not w['fixed'] and w['cls'] != 'cur']
    cur = [w for w in ws if not w['fixed'] and w['cls'] == 'cur']
    key = lambda w: (w['defs'][0], w['reg'])
    if opt.get('line'):
        L = code.lines
        key = lambda w: (code.bof[w['defs'][0]], L.get(w['defs'][0], 0), w['defs'][0])
    p1.sort(key=key)
    ck = opt.get('curkey')
    if ck:
        def fu(w):
            u = [x for x in w['uses'] if x not in w['defs']] or w['uses']
            return u[0] if u else w['defs'][0]
        if ck == 'use':
            cur.sort(key=lambda w: (fu(w), w['defs'][0]))
        elif ck == 'arguse':
            def k2(w):
                u = fu(w)
                t_ = code.ins[u][1]
                sink = candset.mnem(t_) == 'push' or (opt.get('store') and re.match(r'mov (byte|word|dword) ptr \[[^\]]*\], (e?[acd]x|[acd][lh])$', t_))
                if sink and code.bof[u] == code.bof[w['defs'][0]]:
                    return (u, w['defs'][0])
                return (w['defs'][0], w['defs'][0])
            cur.sort(key=k2)
        elif ck == 'blockuse':
            cur.sort(key=lambda w: ((fu(w) if code.bof[fu(w)] == code.bof[w['defs'][0]] else w['defs'][0]), w['defs'][0]))
    else:
        cur.sort(key=key)
    done = list(fixed)
    res = []
    import bisect
    if not hasattr(code, 'mention'):
        code.mention = {r: [i for i, (o, t, g) in enumerate(code.ins) if re.search(r'\b(%s)\b' % '|'.join(ALIAS[r]), t)] for r in SCR}

    def lastref(r, d):
        L = code.mention[r]
        k = bisect.bisect_left(L, d)
        return L[k - 1] if k else -1

    def choose(sel, w, free, last):
        if not free:
            return None
        d = w['defs'][0]
        if sel == 'low':
            return free[0]
        if sel == 'lru':
            return min(free, key=lambda r: (lastref(r, d), SCR.index(r)))
        if sel == 'mru':
            return max(free, key=lambda r: (lastref(r, d), -SCR.index(r)))
        # cursor
        if last is None:
            order = list(SCR)
        else:
            s_ = SCR.index(last)
            order = [SCR[(s_ + k) % 3] for k in (1, 2, 3)]
        return next((r for r in order if r in free), None)
    p1sel = opt.get('p1sel', 'low')
    cursel = opt.get('cursel', 'cursor')
    last = None
    po = opt.get('p1order')
    if po == 'uses':
        p1.sort(key=lambda w: (-w['nuse'], key(w)))
    elif po == 'len':
        p1.sort(key=lambda w: (-len(w['occ']), key(w)))
    elif po == 'short':
        p1.sort(key=lambda w: (len(w['occ']), key(w)))
    if opt.get('onepass'):
        seq = sorted(p1 + cur, key=key)
    else:
        seq = p1 + cur
    for w in seq:
        busy = {u['reg'] for u in done if interfere(u, w, opt)}
        if opt.get('argbusy') and w['cls'] == 'cur':
            u0 = [x for x in w['uses'] if x not in w['defs']]
            if u0 and candset.mnem(code.ins[u0[0]][1]) == 'push' and code.bof[u0[0]] == code.bof[w['defs'][0]]:
                pt = u0[0] - 1
                busy = {u['reg'] for u in done if pt in u['liveout'] and u is not w}
        free = [r for r in SCR if r not in busy]
        if w['cls'] == 'cur':
            ls = opt.get('last')
            if ls:
                pool = [u for u in ws if u['defs'][0] < w['defs'][0] and (ls == 'allfixed' or not u['fixed'])
                        and (ls != 'curfixed' or u['fixed'] or u['cls'] == 'cur')]
                last = max(pool, key=lambda u: u['defs'][0])['reg'] if pool else None
            res.append((w, choose(cursel, w, free, last), len(free)))
            last = w['reg']
        else:
            res.append((w, choose(p1sel, w, free, None), len(free)))
        done.append(w)
    return res


def analyse(f, model, sym):
    code = side_code(f)
    if code is None or len(code.ins) < 3:
        return []
    lm = {}
    if f['cod']:
        lm = {off: ln for off, ln, tx in f['cod'][0]}
    code.lines = {i: lm[o] for i, (o, t, g) in enumerate(code.ins) if o in lm}
    R = rw_of(code, sym)
    ws = []
    for r in SCR:
        ws += webs(code, r, R[r], model)
    for w in ws:
        if not w['fixed']:
            w['cls'] = classify(code, w, model)
            if w['cls'] in model.get('tocur', ()):
                w['cls0'] = w['cls']
                w['cls'] = 'cur'
            w['ctx'] = context(code, w)
    return code, ws, predict(code, ws, model)


def side_code(f):
    rows = f['rows']
    ins = [(x[0], x[1], x[3]) for k, o, x in rows if x is not None]
    if not ins:
        return None
    tabs = {}
    if f['cod']:
        cins, labels, tables = f['cod']
        for off, ln, tx in cins:
            m = re.search(r'(\$L\d+)\[', tx)
            if tx.startswith('jmp') and m and m.group(1) in tables:
                tabs[off] = [labels[x] for x in tables[m.group(1)] if x in labels]
    return candset.Code(ins, tabs)


def do_file(args):
    path, models, only = args
    d = pickle.load(open(path, 'rb'))
    unit = os.path.basename(path)[:-4].replace('__', '/')
    text = open(fe.R + '/' + unit, encoding='latin-1').read() if os.path.exists(fe.R + '/' + unit) else ''
    asm = candset.asm_markers(text) if text else set()
    out = []
    for addr, f in d.items():
        if not f['exact'] or addr in asm or (only and addr not in only):
            continue
        for m in models:
            try:
                r = analyse(f, MODELS[m], f['sym'])
            except Exception as e:
                continue
            if not r:
                continue
            code, ws, res = r
            for w, pred, nfree in res:
                out.append(dict(unit=unit, addr=addr, model=m, cls=w['cls'], ctx=w['ctx'], reg=w['reg'], pred=pred,
                                nfree=nfree, d=w['defs'][0], ins=code.ins[w['defs'][0]][1], nuse=w['nuse']))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('corpus')
    ap.add_argument('--split', default='all')
    ap.add_argument('--model', default='v3')
    ap.add_argument('--jobs', type=int, default=12)
    ap.add_argument('--dump', default=None)
    ap.add_argument('--only', default='')
    ap.add_argument('-v', type=int, default=0)
    a = ap.parse_args()
    models = a.model.split(',')
    only = {int(x, 16) for x in a.only.split(',') if x}
    files = sorted(os.path.join(a.corpus, x) for x in os.listdir(a.corpus) if x.endswith('.pkl'))
    rows = []
    with Pool(a.jobs) as p:
        for o in p.imap_unordered(do_file, [(f, models, only) for f in files]):
            rows += o
    if a.split != 'all':
        rows = [r for r in rows if held_out(r['unit']) == (a.split == 'test')]
    for m in models:
        R = [r for r in rows if r['model'] == m]
        tab = collections.defaultdict(lambda: [0, 0, 0, 0])
        for r in R:
            for k in ('ALL', r['cls'], r['cls'] + '/' + r['ctx']):
                t = tab[k]
                t[0] += 1
                t[1] += r['pred'] == r['reg']
                if r['nfree'] > 1:
                    t[2] += 1
                    t[3] += r['pred'] == r['reg']
        print('model %s: %d values in %d functions' % (m, len(R), len({(r['unit'], r['addr']) for r in R})))
        for k in sorted(tab, key=lambda k: (k != 'ALL', '/' in k, -tab[k][0])):
            t = tab[k]
            if '/' in k and t[0] < 150 and not a.v:
                continue
            print('  %-22s %6d  all %5.1f%%   choice %6d %5.1f%%' % (k, t[0], 100.0 * t[1] / t[0], t[2], 100.0 * t[3] / max(t[2], 1)))
        if a.dump:
            bad = [r for r in R if (r['cls'] == a.dump or r['cls'] + '/' + r['ctx'] == a.dump) and r['pred'] != r['reg'] and r['nfree'] > 1]
            for r in bad[::max(1, len(bad) // 30)][:30]:
                print('   %s %08X @%d %-34s actual %s pred %s nfree %d' % (r['unit'], r['addr'], r['d'], r['ins'], r['reg'], r['pred'], r['nfree']))


if __name__ == '__main__':
    main()


def dying_operand_regs(code, w, ws_by_reg):
    """scratch registers read by w's first def whose web ends there (dies at the def)"""
    d = w['defs'][0]
    t = code.ins[d][1]
    src = t.split(',', 1)[1] if ',' in t else ''
    out = []
    for r in SCR:
        if re.search(r'\b(%s)\b' % '|'.join(ALIAS[r]), src):
            for u in ws_by_reg[r]:
                if d in u['uses'] and d not in u['liveout']:
                    out.append(r)
    return out
