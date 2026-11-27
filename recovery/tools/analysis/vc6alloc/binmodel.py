#!/usr/bin/env python3
"""binmodel.py eval CORPUS [--split train|test|all] [--variants V,..] [--jobs N] [--fails N]
   binmodel.py slots SLOTS.pkl [--split ..]                      (slotorder.py extract output)
   binmodel.py show CORPUS 0xADDR [--side image|ours]            one function: candidates, priorities, order, picks
   binmodel.py leads CORPUS [--json OUT] [--only 0xADDR,..]       non-exact functions: first decision that differs

vc6alloc v8: the allocator rules READ FROM THE BACK END (BACKEND.md sections 3, 4, 5, 11) run over listing-level
live ranges, instead of the rules fitted from listings (model.py, scratch.py, slotorder.py).

  global allocator (color.c)  every non-temporary web of eax, ecx, edx, esi, edi, ebx (, ebp under /Oy) is a
      candidate.  weight = sum cost * 2^depth; priority = sum over blocks of N * blockcost (referenced) or -N
      (spanned), N = (busy physical registers + live candidates + referenced candidates) * 2^depth; decision order
      = priority descending, ties to the later defining tuple of the backward walk (later block, earlier in the
      block); pick = lowest score over eax, ecx, edx, esi, edi, ebx, ebp among the available registers (score =
      -own copy preferences + undecided neighbours' preferences + 100 * weight of a neighbour with one register
      left); availability = class set minus registers named by fixed-register tuples inside the range (call,
      shift count, cdq/idiv, string instructions), byte use restricts to eax, ecx, edx, ebx.
  temporaries (regasg.c)      single-definition single-use scratch webs, in definition order: round robin over eax,
      ecx, edx from a per-function pointer, first free and not in conflict, pointer left after the pick; else
      first fit over the whole order.
  frame slots (stack.c)       symbols sorted by size ascending, static reference count descending, first reference;
      first fit from the newest slot to the oldest (no interference, slot at least half the symbol's size);
      offsets handed out first slot nearest ebp.

What the listing cannot supply (each is a variant or a reported error class, see README v8):
  the IL reference counts before CSE, tail merging and copy elision; which webs were candidates and which
  temporaries; ranges before splitting; N's true inputs; equal-key hash order; IL (pre-scheduling) tuple order."""
import sys, os, re, json, pickle, argparse, collections, zlib, functools
from multiprocessing import Pool
H = os.path.dirname(os.path.abspath(__file__))
A = os.path.dirname(H)
sys.path.insert(0, os.path.dirname(A))
sys.path.insert(0, A)
sys.path.insert(0, H)
import fe
import candset
import features  # patches candset.reads_writes (exact string instructions)
import scratch

ORDER = ('eax', 'ecx', 'edx', 'esi', 'edi', 'ebx', 'ebp')  # class 0 list at 0x107a09f0
SCR = ('eax', 'ecx', 'edx')
CSR = ('esi', 'edi', 'ebx', 'ebp')
BYTEOK = ('eax', 'ecx', 'edx', 'ebx')
ALIAS = candset.ALIAS
STR = scratch.STR
B8 = {'eax': ('al', 'ah'), 'ecx': ('cl', 'ch'), 'edx': ('dl', 'dh'), 'ebx': ('bl', 'bh')}
CONSTDEF = re.compile(r'(xor|sub) (e\w\w), \2$|or e\w\w, (0xffffffff|-1)$|mov e\w\w, (-?0x[0-9a-f]+|-?\d+|<r>)$')
COPYDEF = re.compile(r'mov (e\w\w), (e[abcd]x|e[sd]i|ebp)$')
PARAMLOAD = re.compile(r'mov(?:sx|zx)? e\w\w, (?:dword|word|byte) ptr \[ebp \+ (0x[0-9a-f]+|\d+)\]$')

# variants: the parts of the binary's rule the listing cannot pin, measured side by side
BASE = dict(N='ref', cdef_const=1, cdef_copy=1, cuse_const=1, tie='def', slots=1, pref=1, guard=1, entry0=1,
            busy=1, cls='v3', tkey='arguse', order='bin')
VARIANTS = {
    'v8': dict(N='ref'),                   # tracer: n_b = candidates referenced in the block
    'v8-Nfull': dict(N='full'),            # BACKEND 3.2 static reading: busy registers + live + referenced
    'v8-Nliveref': dict(N='liveref'),      # no busy physical registers
    'v8-N1': dict(N='one'),                # no N at all (plain weight)
    'v8-copy0': dict(cdef_const=0, cdef_copy=0),
    'v8-copy2': dict(cdef_const=2, cdef_copy=2),
    'v8-const2': dict(cuse_const=2),
    'v8-nopref': dict(pref=0),
    'v8-noguard': dict(guard=0),
    'v8-tieuse': dict(tie='use'),
    'v8-noslots': dict(slots=0),
    'v8-tdef': dict(tkey='def'),
    'fitted': dict(order='fitted'),        # model.py default's order key on the same webs, same pick
}


def held_out(unit):
    return zlib.crc32(unit.encode()) % 5 == 0


# ------------------------------------------------------------------------------------------------- extraction
def side_code(f, side):
    return features.side_code(f, side)


def rw_rows(code, sym, regs):
    R = scratch.rw_of(code, sym)
    texts = [t for (o, t, g) in code.ins]
    for r in regs:
        if r in SCR:
            continue
        rows = []
        for i, t in enumerate(texts):
            if i in code.skip:
                rows.append((False, False, False, False))
                continue
            rd, wr = candset.reads_writes(t, r)
            fx = bool(STR.match(t))
            rows.append((rd, wr, fx and rd, fx and wr))
        R[r] = rows
    return R


def extract(f, side='image'):
    """-> dict(code, regs, webs, blocks info) or None.  A web: reg, defs, uses, liveout, fixed, cls (V candidate / T
    temporary / F fixed), refs per block, avail, byte, prefs"""
    code = side_code(f, side)
    if code is None or len(code.ins) < 3:
        return None
    n = len(code.ins)
    texts = [t for (o, t, g) in code.ins]
    oy = not getattr(code, 'frame_ebp', False)
    regs = [r for r in ORDER if r != 'ebp' or oy]
    lm = {}
    if f.get('cod'):
        lm = {off: ln for off, ln, tx in f['cod'][0]}
    if side == 'ours':
        code.lines = {i: lm[o] for i, (o, t, g) in enumerate(code.ins) if o in lm}
    else:
        o2c = {o[0]: c[0] for k, o, c in f['rows'] if o is not None and c is not None}
        code.lines = {i: lm[o2c[o]] for i, (o, t, g) in enumerate(code.ins) if o in o2c and o2c[o] in lm}
    R = rw_rows(code, f['sym'], regs)
    opt = scratch.MODELS['v3']
    webs = []
    for r in regs:
        for w in scratch.webs(code, r, R[r], opt):
            webs.append(w)
    owner = {}  # (reg, instruction) -> web index, for defs and uses
    for k, w in enumerate(webs):
        w['k'] = k
        for i in w['defs']:
            owner[(w['reg'], i, 'd')] = k
        for i in w['uses']:
            owner[(w['reg'], i, 'u')] = k
    # fixed-register clobbers per instruction (registers a tuple names without a web of its own: call, cdq, idiv)
    clob = collections.defaultdict(set)
    for i, t in enumerate(texts):
        if i in code.skip:
            continue
        mn = candset.mnem(t)
        if mn == 'call':
            clob[i] |= set(SCR)
        elif mn == 'cdq':
            clob[i].add('edx')
        elif mn in ('idiv', 'div') or (mn in ('imul', 'mul') and len(candset.ops(t)) == 1):
            clob[i] |= {'eax', 'edx'}
        elif STR.match(t):
            clob[i] |= {'esi', 'edi'} if re.search(r'movs|cmps', t) else {'edi'}
            if t.startswith('rep'):
                clob[i].add('ecx')
    nb = len(code.starts)
    for w in webs:
        r = w['reg']
        w['refs'] = sorted(set(w['defs']) | set(w['uses']))
        w['livep'] = set(w['liveout']) | set(w['refs'])
        w['first'] = w['defs'][0] if w['defs'] else w['uses'][0]
        nonfx = not w['fixed']
        if w['fixed']:
            w['cls'] = 'F'
            w['scls'] = 'fixed'
        elif r in SCR:
            c = scratch.classify(code, w, opt)
            w['scls'] = c
            w['cls'] = 'T' if c == 'cur' else 'V'
        else:
            scratch.classify(code, w, opt)
            w['scls'] = 'cs'
            w['cls'] = 'V'
        pat = B8.get(r)
        w['byte'] = bool(pat) and any(re.search(r'\b(%s)\b' % '|'.join(pat), texts[i]) for i in w['refs'])
        # availability: class set minus registers named by fixed tuples while the web is live across them
        av = set(regs)
        for i in w['liveout']:
            if i in w['defs'] and i not in w['uses']:
                continue
            av -= clob.get(i, set()) - ({r} if (i in w['defs']) else set())
        w['xcall'] = any(candset.mnem(texts[i]) == 'call' and i not in w['defs'] for i in w['liveout'])
        w['avail0'] = av
        d0 = texts[w['first']]
        w['const'] = bool(w['defs']) and all(CONSTDEF.match(texts[d]) for d in w['defs'])
        m = COPYDEF.match(d0)
        w['entry'] = bool(PARAMLOAD.match(d0)) or bool(m and m.group(2) == 'ecx' and w['first'] < 14 and (('ecx', w['first'], 'u') not in owner))
        w['this'] = bool(m and m.group(2) == 'ecx' and w['first'] < 14 and (('ecx', w['first'], 'u') not in owner))
        w['prefs'] = collections.Counter()   # register name or ('w', web index) -> count
    # copies: `mov ra, rb`
    for i, t in enumerate(texts):
        m = COPYDEF.match(t)
        if not m or i in code.skip:
            continue
        a, b = owner.get((m.group(1), i, 'd')), owner.get((m.group(2), i, 'u'))
        if a is None:
            continue
        wa = webs[a]
        if b is None:
            if m.group(2) in SCR:
                wa['prefs'][m.group(2)] += 1  # entry register (this in ecx, a fastcall argument)
            continue
        wb = webs[b]
        if wb['cls'] == 'F':
            wa['prefs'][wb['reg']] += 1
        else:
            wa['prefs'][('w', b)] += 1
        if wa['cls'] == 'F':
            wb['prefs'][wa['reg']] += 1
        else:
            wb['prefs'][('w', a)] += 1
    # fixed webs make their register unavailable to every web live across them
    by_i = collections.defaultdict(list)
    for w in webs:
        for i in w['liveout']:
            by_i[i].append(w['k'])
    inter = [set() for _ in webs]
    for i, ks in by_i.items():
        for a in ks:
            for b in ks:
                if a != b:
                    inter[a].add(b)
    for w in webs:
        w['inter'] = inter[w['k']]
        for j in inter[w['k']]:
            if webs[j]['cls'] == 'F':
                w['avail0'] = w['avail0'] - {webs[j]['reg']}
        if w['byte']:
            w['avail0'] = w['avail0'] & set(BYTEOK)
    # frame slots as candidates of N (variables that lost: referenced twice or more, never address-taken)
    slotref = collections.defaultdict(list)
    lea = set()
    for i, t in enumerate(texts):
        if i in code.skip:
            continue
        for o in candset.ops(t):
            s = candset.slot_name(o)
            if s:
                if t.startswith('lea'):
                    lea.add(s)
                else:
                    slotref[s].append(i)
    slots = {s: v for s, v in slotref.items() if len(v) >= 2 and s not in lea}
    return dict(code=code, regs=regs, oy=oy, webs=webs, texts=texts, clob=clob, slots=slots, nb=nb, R=R)


# ------------------------------------------------------------------------------------------------- global model
def prepare(X, P):
    """weights, priorities and tie keys of the candidates (BACKEND 3.2)"""
    code, webs, texts = X['code'], X['webs'], X['texts']
    nb = X['nb']
    bof = code.bof
    depth = code.depth
    cand = [w for w in webs if w['cls'] == 'V']
    refc = [0] * nb
    livec = [0] * nb
    busy = [set() for _ in range(nb)]
    for w in webs:
        w['refb'] = collections.Counter(bof[i] for i in w['refs'])
        w['liveb'] = {bof[i] for i in w['livep']}
        if w['cls'] == 'V':
            for b in w['refb']:
                refc[b] += 1
            for b in w['liveb']:
                livec[b] += 1
        elif w['cls'] == 'F':
            for b in w['liveb']:
                busy[b].add(w['reg'])
    for i, rs in X['clob'].items():
        busy[bof[i]] |= rs
    if P['slots']:
        for s, v in X['slots'].items():
            bs = {bof[i] for i in v}
            for b in bs:
                refc[b] += 1
            for b in range(min(bs), max(bs) + 1):
                livec[b] += 1
    Nb = []
    for b in range(nb):
        if P['N'] == 'full':
            x = len(busy[b]) + livec[b] + refc[b]
        elif P['N'] == 'liveref':
            x = livec[b] + refc[b]
        elif P['N'] == 'ref':
            x = refc[b]
        else:
            x = 1
        if refc[b] == 0 and P['N'] != 'one':
            x = 0 if P['N'] == 'ref' else x
        Nb.append(x * (1 << min(depth[b], 12)))
    X['Nb'] = Nb
    # the fitted model's n_b: callee-saved units and slot homes referenced in the block
    nfit = [0] * nb
    for w in cand:
        if w['reg'] in CSR:
            for b in w['refb']:
                nfit[b] += 1
    for s, v in X['slots'].items():
        for b in {bof[i] for i in v}:
            nfit[b] += 1
    X['nfit'] = nfit
    for w in webs:
        if w['cls'] == 'T':
            continue
        cost = collections.Counter()
        weight = 0
        for i in w['refs']:
            c = 0
            if i in w['uses']:
                c += P['cuse_const'] if w['const'] else 2
            if i in w['defs']:
                t = texts[i]
                if w['entry'] and i == w['first'] and P['entry0']:
                    c += 0
                elif CONSTDEF.match(t):
                    c += P['cdef_const']
                elif COPYDEF.match(t):
                    c += P['cdef_copy']
                else:
                    c += 2
            b = bof[i]
            cost[b] += c
            weight += c * (1 << min(depth[b], 12))
        w['weight'] = weight
        pr = 0
        for b in w['liveb']:
            if b in w['refb']:
                pr += Nb[b] * cost[b]
            else:
                pr -= Nb[b]
        w['prio'] = pr
        fu = [u for u in w['uses'] if u not in w['defs']] or w['uses'] or w['refs']
        w['firstuse'] = fu[0]
        k = w['firstuse'] if (P['tie'] == 'use' or w['entry']) else w['first']
        w['tiekey'] = (bof[k], -k)
        # fitted score (model.py default): n_b * 2^depth per reference, case blocks half, live-through -0.5
        sc = 0.0
        for b, kk in w['refb'].items():
            sc += kk * nfit[b] * 2 ** depth[b] * (0.5 if code.case[b] else 1)
        for b in w['liveb']:
            if b not in w['refb'] and nfit[b]:
                sc -= 0.5 * nfit[b] * 2 ** depth[b]
        if w['const']:
            sc *= 0.5
        w['fit'] = sc


def fitted_better(a, b, code):
    if a['xcall'] != b['xcall']:
        return a['xcall']
    if not a['xcall'] and not b['xcall']:
        if len(a['refs']) != len(b['refs']):
            return len(a['refs']) > len(b['refs'])
        if len(a['livep']) != len(b['livep']):
            return len(a['livep']) > len(b['livep'])
    if a['fit'] != b['fit']:
        return a['fit'] > b['fit']
    ba, bb = code.bof[a['firstuse']], code.bof[b['firstuse']]
    if ba != bb:
        return ba > bb
    if a['const'] and b['const']:
        return a['firstuse'] > b['firstuse']
    return a['firstuse'] < b['firstuse']


def decision_order(X, P):
    cand = [w for w in X['webs'] if w['cls'] == 'V']
    if P['order'] == 'fitted':
        code = X['code']
        cmp = lambda a, b: -1 if fitted_better(a, b, code) else (1 if fitted_better(b, a, code) else 0)
        return sorted(cand, key=functools.cmp_to_key(cmp))
    return sorted(cand, key=lambda w: (-w['prio'], -w['tiekey'][0], -w['tiekey'][1], w['k']))


def better(a, b, X, P):
    if P['order'] == 'fitted':
        return fitted_better(a, b, X['code'])
    return (-a['prio'], -a['tiekey'][0], -a['tiekey'][1]) < (-b['prio'], -b['tiekey'][0], -b['tiekey'][1])


def color(X, P, mode='sim'):
    """decide every candidate in order.  mode sim: earlier decisions are the model's; local: the listing's.
    -> list of (web, predicted, nfree, scores)"""
    webs = X['webs']
    order = decision_order(X, P)
    reg = {}       # web index -> register used for later decisions
    for w in webs:
        if w['cls'] == 'F':
            reg[w['k']] = w['reg']
    out = []
    undec = {w['k'] for w in order}
    cur_av = {w['k']: set(w['avail0']) for w in order}
    for w in order:
        k = w['k']
        undec.discard(k)
        free = cur_av[k]
        score = collections.Counter()
        if P['pref']:
            for j in w['inter']:
                if j in undec and webs[j].get('weight', 0) > 0:
                    nj = webs[j]
                    for p, c in nj['prefs'].items():
                        pr = p if isinstance(p, str) else reg.get(p[1])
                        if pr and pr in cur_av[j]:
                            score[pr] += c
            for p, c in w['prefs'].items():
                pr = p if isinstance(p, str) else reg.get(p[1])
                if pr:
                    score[pr] -= c
        if P['guard']:
            for j in w['inter']:
                if j in undec and len(cur_av[j]) == 1 and webs[j].get('weight', 0) > 0:
                    score[next(iter(cur_av[j]))] += 100 * webs[j]['weight']
        best = None
        for r in X['regs']:
            if r in free and (best is None or score[r] < score[best]):
                best = r
        out.append((w, best, len(free), dict(score)))
        used = best if mode == 'sim' else w['reg']
        if used is None:
            used = 'mem'
        reg[k] = used
        for j in w['inter']:
            if j in undec:
                cur_av[j].discard(used)
    return out


# ------------------------------------------------------------------------------------------------- temporaries
def temps(X, P, mode='local', vreg=None):
    """round robin (BACKEND 4).  mode local: the pointer follows the listing's previous temporary; chain: the
    model's own.  Variables and fixed webs keep the listing's registers unless vreg (web index -> register) is given.
    -> list of (web, predicted, nfree, pointer)"""
    code, webs, texts = X['code'], X['webs'], X['texts']
    T = [w for w in webs if w['cls'] == 'T']

    def key(w):
        d = w['defs'][0]
        if P['tkey'] == 'arguse':
            u = [x for x in w['uses'] if x not in w['defs']] or w['uses']
            if u and candset.mnem(texts[u[0]]) == 'push' and code.bof[u[0]] == code.bof[d]:
                return (u[0], d)
        return (d, d)
    T.sort(key=key)
    reg = {}
    for w in webs:
        if w['cls'] != 'T':
            reg[w['k']] = (vreg or {}).get(w['k'], w['reg'])
    ptr = 0
    out = []
    for w in T:
        busy = {reg[j] for j in w['inter'] if j in reg}
        av = set(w['avail0'])
        free = [r for r in SCR if r not in busy and r in av]
        pick = None
        for s in range(3):
            r = SCR[(ptr + s) % 3]
            if r in free:
                pick = r
                break
        if pick is None:
            pick = next((r for r in X['regs'] if r not in busy and r in av), None)
        out.append((w, pick, len(free), SCR[ptr]))
        used = pick if mode == 'chain' else w['reg']
        reg[w['k']] = used if used else w['reg']
        if used in SCR:
            ptr = (SCR.index(used) + 1) % 3
    return out


# ------------------------------------------------------------------------------------------------- labels
def labelled(X):
    """(earlier, later) pairs certain from the pick rule among the callee-saved registers (order.py's labels on
    these webs): a candidate in callee-saved register k for which a lower one j was available was decided after the
    single interfering candidate that holds j"""
    webs = X['webs']
    cs = [r for r in X['regs'] if r in CSR]
    out = []
    for w in webs:
        if w['cls'] != 'V' or w['reg'] not in cs:
            continue
        k = cs.index(w['reg'])
        for j in range(k):
            r = cs[j]
            if r not in w['avail0']:
                continue
            if r == 'ebx' and w['reg'] == 'ebp':
                continue
            hold = [x for x in w['inter'] if webs[x]['reg'] == r]
            if len(hold) == 1 and webs[hold[0]]['cls'] == 'V':
                out.append((hold[0], w['k']))
    return out


# ------------------------------------------------------------------------------------------------- evaluation
def eval_fn(f, variants):
    X = extract(f, 'image')
    if X is None:
        return None
    res = {}
    webs = X['webs']
    for name in variants:
        P = dict(BASE)
        P.update(VARIANTS[name])
        prepare(X, P)
        r = dict(rows=[])
        for mode in ('sim', 'local'):
            for w, pred, nfree, sc in color(X, P, mode):
                r['rows'].append((mode, 'cs' if w['reg'] in CSR else 'scrV', w['scls'], pred == w['reg'], nfree, w['k'],
                                  bool(w['prefs']), w['byte']))
        lab = labelled(X)
        r['pairs'] = [(better(webs[e], webs[l], X, P), webs[e]['prio'] == webs[l]['prio']) for e, l in lab]
        for mode in ('local', 'chain'):
            for w, pred, nfree, ptr in temps(X, P, mode):
                r['rows'].append(('t' + mode, 'T', w['scls'], pred == w['reg'], nfree, w['k'], False, False))
        # full cascade: variables from the simulation, then temporaries chained on them
        vreg = {w['k']: (p or 'mem') for w, p, nf, sc in color(X, P, 'sim')}
        for w, pred, nfree, ptr in temps(X, P, 'chain', vreg):
            r['rows'].append(('tfull', 'T', w['scls'], pred == w['reg'], nfree, w['k'], False, False))
        res[name] = r
    nslotpiece = sum(1 for w in webs if w['cls'] == 'V' and re.match(r'mov e\w\w, dword ptr \[ebp', X['texts'][w['first']]))
    return dict(res=res, nV=sum(1 for w in webs if w['cls'] == 'V'), nT=sum(1 for w in webs if w['cls'] == 'T'),
                ncs=sum(1 for w in webs if w['cls'] == 'V' and w['reg'] in CSR), pieces=nslotpiece, ninsn=len(X['texts']))


def do_file(args):
    path, variants, only, want_exact = args
    d = pickle.load(open(path, 'rb'))
    unit = os.path.basename(path)[:-4].replace('__', '/')
    text = open(fe.R + '/' + unit, encoding='latin-1').read() if os.path.exists(fe.R + '/' + unit) else ''
    asm = candset.asm_markers(text) if text else set()
    out = {}
    for addr, f in d.items():
        if f['exact'] != want_exact or addr in asm or (only and addr not in only):
            continue
        try:
            r = eval_fn(f, variants)
        except Exception as e:
            r = None
        if r:
            r.update(unit=unit, sym=f['sym'])
            out[addr] = r
    return out


def pct(a, b):
    return '%5.1f%% (%d/%d)' % (100.0 * a / b, a, b) if b else '    -'


def cmd_eval(a):
    variants = a.variants.split(',')
    files = sorted(os.path.join(a.corpus, x) for x in os.listdir(a.corpus) if x.endswith('.pkl'))
    R = {}
    with Pool(a.jobs) as p:
        for o in p.imap_unordered(do_file, [(f, variants, None, True) for f in files]):
            R.update(o)
    splits = ['train', 'test'] if a.split == 'both' else [a.split]
    for sp in splits:
        addrs = [x for x in sorted(R) if sp == 'all' or held_out(R[x]['unit']) == (sp == 'test')]
        print('== split %s: %d functions, %d with candidates, %d with callee-saved candidates' % (
            sp, len(addrs), sum(1 for x in addrs if R[x]['nV']), sum(1 for x in addrs if R[x]['ncs'])))
        for name in variants:
            t = collections.defaultdict(lambda: [0, 0])
            fn = collections.defaultdict(lambda: [0, 0])
            for x in addrs:
                r = R[x]['res'][name]
                per = collections.defaultdict(lambda: [0, 0])
                for mode, cls, scls, hit, nfree, k, pf, by in r['rows']:
                    for key in ((mode, cls), (mode, cls, 'choice') if nfree > 1 else None, (mode, 'scls', scls),
                                (mode, cls, 'pref') if pf else None, (mode, cls, 'byte') if by else None,
                                (mode, 'V') if cls != 'T' else None):
                        if key:
                            t[key][0] += hit
                            t[key][1] += 1
                    per[(mode, cls)][0] += hit
                    per[(mode, cls)][1] += 1
                    if cls != 'T':
                        per[(mode, 'V')][0] += hit
                        per[(mode, 'V')][1] += 1
                    per[('all', mode)][0] += hit
                    per[('all', mode)][1] += 1
                for key, (h, n) in per.items():
                    fn[key][0] += h == n
                    fn[key][1] += 1
                # whole function: sim variables + tfull temporaries
                hs = sum(h for (m, c), (h, n) in per.items() if m in ('sim', 'tfull'))
                ns = sum(n for (m, c), (h, n) in per.items() if m in ('sim', 'tfull'))
                if ns:
                    fn['whole'][0] += hs == ns
                    fn['whole'][1] += 1
                for h, tie in r['pairs']:
                    t['pairs'][0] += h
                    t['pairs'][1] += 1
                    if tie:
                        t['pairs-tie'][0] += h
                        t['pairs-tie'][1] += 1
                # by piece presence
                key = 'cs-fn-pieces' if R[x]['pieces'] else 'cs-fn-nopieces'
                if ('sim', 'cs') in per:
                    h, n = per[('sim', 'cs')]
                    t[key][0] += h
                    t[key][1] += n
            print('-- %s' % name)
            print('   callee-saved order pairs      %s   exact-priority ties %s' % (pct(*t['pairs']), pct(*t['pairs-tie'])))
            print('   callee-saved webs  sim %s  functions all right %s | local %s' % (
                pct(*t[('sim', 'cs')]), pct(*fn[('sim', 'cs')]), pct(*t[('local', 'cs')])))
            print('      sim, functions without slot pieces %s, with %s' % (pct(*t['cs-fn-nopieces']), pct(*t['cs-fn-pieces'])))
            print('   scratch variables  sim %s  functions %s | local %s  (choice only: %s)' % (
                pct(*t[('sim', 'scrV')]), pct(*fn[('sim', 'scrV')]), pct(*t[('local', 'scrV')]), pct(*t[('local', 'scrV', 'choice')])))
            print('   all variables      sim %s  functions %s | local %s' % (pct(*t[('sim', 'V')]), pct(*fn[('sim', 'V')]), pct(*t[('local', 'V')])))
            print('      with a copy preference: local cs %s scratch %s; byte: %s' % (
                pct(*t[('local', 'cs', 'pref')]), pct(*t[('local', 'scrV', 'pref')]), pct(*t[('local', 'scrV', 'byte')])))
            print('   temporaries        local %s (choice %s) | chained pointer %s | full cascade %s  functions %s' % (
                pct(*t[('tlocal', 'T')]), pct(*t[('tlocal', 'T', 'choice')]), pct(*t[('tchain', 'T')]), pct(*t[('tfull', 'T')]), pct(*fn[('tfull', 'T')])))
            print('   whole function (variables sim + temporaries cascade) %s' % pct(*fn['whole']))
            if a.v:
                for key in sorted(k for k in t if len(k) == 3 and k[1] == 'scls'):
                    print('      %-8s %-10s %s' % (key[0], key[2], pct(*t[key])))


# ------------------------------------------------------------------------------------------------- frame slots
def slot_units(fn):
    import slotorder
    S = slotorder.slots_of(fn, sel='all')
    return S


def static_count(u):
    return u['n'] + u['kinds'].count('rw')


def walk_order(units):
    """the sorted list of 0x10735188 replayed: references in instruction order, each adds 1 (a read-modify-write
    2); a symbol enters at the end of its size group and moves ahead of a predecessor of the same size only when
    its count becomes strictly greater.  Equal final counts therefore keep the order in which they were REACHED."""
    ev = []
    for i, u in enumerate(units):
        for x, k in zip(u['idx'], u['kinds']):
            ev.append((x, 0, i))
            if k == 'rw':
                ev.append((x, 1, i))
    ev.sort()
    lst = []
    cnt = collections.Counter()
    for x, _, i in ev:
        cnt[i] += 1
        if i not in lst:
            # end of its size group
            pos = len(lst)
            while pos > 0 and units[lst[pos - 1]]['size'] > units[i]['size']:
                pos -= 1
            lst.insert(pos, i)
        pos = lst.index(i)
        while pos > 0 and units[lst[pos - 1]]['size'] == units[i]['size'] and cnt[lst[pos - 1]] < cnt[i]:
            lst[pos - 1], lst[pos] = lst[pos], lst[pos - 1]
            pos -= 1
    return lst


def pack(units, P):
    """stack.c: sort (size asc, count desc, first reference), first fit newest -> oldest.  -> list of slots (lists
    of unit indices) in creation order"""
    if P.get('dyn', 1):
        order = walk_order(units)
    else:
        order = sorted(range(len(units)), key=lambda i: (units[i]['size'], -static_count(units[i]), units[i]['first']))
    slots = []
    for i in order:
        u = units[i]
        placed = False
        if P.get('share', 1):
            for s in reversed(slots):
                if s['size'] * 2 < u['size']:
                    continue
                if any(overlap(u, units[j]) for j in s['units']):
                    continue
                s['units'].append(i)
                s['size'] = max(s['size'], u['size'])
                placed = True
                break
        if not placed:
            slots.append(dict(size=u['size'], units=[i]))
    return order, slots


def overlap(a, b):
    return not (a['hi'] < b['lo'] or b['hi'] < a['lo'])


def cmd_slots(a):
    import slotorder
    F = pickle.load(open(a.slots, 'rb'))
    for sp in (['train', 'test'] if a.split == 'both' else [a.split]):
        st = collections.Counter()
        for addr, fn in F.items():
            if not fn['exact'] or (sp != 'all' and slotorder.test(fn['unit']) != (sp == 'test')):
                continue
            S = slotorder.slots_of(fn, sel='all')
            if len(S) < 1:
                continue
            offs = sorted(S, reverse=True)  # nearest ebp first
            units = []
            for o in offs:
                for u in S[o]:
                    u = dict(u)
                    u['off'] = o
                    units.append(u)
            # sizes: 8 for qword accesses, the gap to the next slot for address-taken / multi-offset symbols, else 4
            lows = sorted(S)
            for u in units:
                if u['lea']:
                    k = lows.index(u['off'])
                    top = lows[k + 1] if k + 1 < len(lows) else 0
                    u['size'] = max(4, top - u['off'])
                else:
                    u['size'] = u['width']
                u['lo'], u['hi'] = u['first'], u['last']
            order, slots = pack(units, dict(share=1, dyn=int(os.environ.get('BM_DYN', '1'))))
            rank = {i: r for r, i in enumerate(order)}
            # (1) slot order given the listing's grouping: a slot's key is its first-sorted occupant
            sk = {o: min(rank[i] for i, u in enumerate(units) if u['off'] == o) for o in offs}
            scalar = {o: not any(u['lea'] for u in S[o]) for o in offs}
            good = goods = True
            for x in range(len(offs)):
                for y in range(x + 1, len(offs)):
                    h = sk[offs[x]] < sk[offs[y]]
                    st['pairs'] += 1
                    st['pairs_ok'] += h
                    good &= h
                    if scalar[offs[x]] and scalar[offs[y]]:
                        st['spairs'] += 1
                        st['spairs_ok'] += h
                        goods &= h
                        same = units[[i for i in range(len(units)) if units[i]['off'] == offs[x]][0]]['size'] == \
                            units[[i for i in range(len(units)) if units[i]['off'] == offs[y]][0]]['size']
                        st['spairs_samesize' if same else 'spairs_diffsize'] += 1
                        st[('spairs_samesize' if same else 'spairs_diffsize') + '_ok'] += h
            if len(offs) > 1:
                st['fn'] += 1
                st['fn_ok'] += good
                st['sfn_ok'] += goods
            # (2) grouping: unit pairs sharing a slot, predicted against the listing
            pslot = {}
            for si, s in enumerate(slots):
                for i in s['units']:
                    pslot[i] = si
            allg = True
            for x in range(len(units)):
                for y in range(x + 1, len(units)):
                    act = units[x]['off'] == units[y]['off']
                    prd = pslot[x] == pslot[y]
                    st['g_tp'] += act and prd
                    st['g_fp'] += prd and not act
                    st['g_fn'] += act and not prd
                    allg &= act == prd
            st['gfn'] += 1
            st['gfn_ok'] += allg
            # (3) full: predicted offset = cumulative size in creation order from ebp
            cur = 0
            for s in slots:
                cur -= s['size']
                for i in s['units']:
                    st['units'] += 1
                    st['units_ok'] += units[i]['off'] == cur
        print('== slots, split %s' % sp)
        print('   slot order pairs (listing grouping): all %s  scalar %s  (same size %s, different size %s)' % (
            pct(st['pairs_ok'], st['pairs']), pct(st['spairs_ok'], st['spairs']),
            pct(st['spairs_samesize_ok'], st['spairs_samesize']), pct(st['spairs_diffsize_ok'], st['spairs_diffsize'])))
        print('   functions with every pair right: all %s  scalar %s' % (pct(st['fn_ok'], st['fn']), pct(st['sfn_ok'], st['fn'])))
        tp, fp, fn_ = st['g_tp'], st['g_fp'], st['g_fn']
        print('   grouping (pairs of symbols sharing a slot): precision %s recall %s; functions with the exact grouping %s' % (
            pct(tp, tp + fp), pct(tp, tp + fn_), pct(st['gfn_ok'], st['gfn'])))
        print('   full simulation, symbol at the predicted offset: %s' % pct(st['units_ok'], st['units']))


# ------------------------------------------------------------------------------------------------- show
def fmt_web(X, w):
    t = X['texts'][w['first']]
    ln = X['code'].lines.get(w['first'])
    return '%s %-5s @%d%s `%s` refs %d' % (w['reg'], w['scls'], w['first'], (' L%d' % ln) if ln else '', t[:34], len(w['refs']))


def cmd_show(a):
    addr = int(a.addr, 16)
    for x in sorted(os.listdir(a.corpus)):
        if not x.endswith('.pkl'):
            continue
        d = pickle.load(open(os.path.join(a.corpus, x), 'rb'))
        if addr in d:
            f = d[addr]
            break
    else:
        sys.exit('not in corpus')
    X = extract(f, a.side)
    P = dict(BASE)
    P.update(VARIANTS[a.variant])
    prepare(X, P)
    print('%s %s side %s regs %s blocks %d' % (a.addr, f['sym'][:60], a.side, ' '.join(X['regs']), X['nb']))
    print('N per block:', ' '.join('%d:%d' % (b, n) for b, n in enumerate(X['Nb'])))
    for w, pred, nfree, sc in color(X, P, a.mode):
        print(' %s prio %6d weight %4d tie %s avail %s -> %s %s %s%s' % (
            'ok ' if pred == w['reg'] else 'BAD', w['prio'], w['weight'], w['tiekey'], ''.join(r[1] if r in SCR else r[1:] + ' ' for r in X['regs'] if r in w['avail0']),
            pred, fmt_web(X, w), ('score %s ' % sc) if sc else '', ('prefs %s' % dict(w['prefs'])) if w['prefs'] else ''))
    print('temporaries (pointer before -> pick):')
    for w, pred, nfree, ptr in temps(X, P, 'local'):
        print(' %s ptr %s nfree %d -> %s %s' % ('ok ' if pred == w['reg'] else 'BAD', ptr, nfree, pred, fmt_web(X, w)))


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd')
    e = sub.add_parser('eval')
    e.add_argument('corpus')
    e.add_argument('--split', default='both')
    e.add_argument('--variants', default='v8,fitted')
    e.add_argument('--jobs', type=int, default=12)
    e.add_argument('-v', action='store_true')
    s = sub.add_parser('slots')
    s.add_argument('slots')
    s.add_argument('--split', default='both')
    w = sub.add_parser('show')
    w.add_argument('corpus')
    w.add_argument('addr')
    w.add_argument('--side', default='image')
    w.add_argument('--variant', default='v8')
    w.add_argument('--mode', default='sim')
    l = sub.add_parser('leads')
    l.add_argument('corpus')
    l.add_argument('--json', default=None)
    l.add_argument('--only', default='')
    l.add_argument('--jobs', type=int, default=12)
    a = ap.parse_args()
    if a.cmd == 'eval':
        cmd_eval(a)
    elif a.cmd == 'slots':
        cmd_slots(a)
    elif a.cmd == 'show':
        cmd_show(a)
    elif a.cmd == 'leads':
        sys.exit('leads moved to truth.py leads (tracer ground truth for our side)')


if __name__ == '__main__':
    main()
