#!/usr/bin/env python3
"""candform.py FEATURES.pkl [--kind const|leathis|all] [--split train|test|all] [-v]
Candidate-formation statistics on the exact corpus (features.py image side): for each candidate kind that can be
enumerated from a listing whether or not VC6 formed it, the features of every candidate and whether a unit exists.

const:   every immediate value K at register-capable sites (`mov [m],K`, `push K`, `cmp x,K`, `add/sub/and/or [m],K`,
         `mov r,K`) plus the sites a `#K` unit serves through its register; label = a `#K` callee-saved unit exists.
leathis: every displacement K of `lea x,[this+K]` (the this unit's register as base) plus the sites a `lea:this+K`
         unit serves; label = the unit exists (MATCHING_GUIDE 2.7 "How VC6 forms each kind" (a)).

The predictors (rules) are fixed in PRED below and scored by precision/recall on the held-out split."""
import sys, os, re, pickle, argparse, collections, zlib
H = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, H)


def held_out(unit):
    return zlib.crc32(unit.encode()) % 5 == 0


IMM = r'(-?0x[0-9a-f]+|-?\d+)'
SITE = re.compile(r'^(mov|push|cmp|add|sub|and|or|xor|test)\b')


def imm_sites(t):
    """(value, site class) for a register-capable immediate in instruction text t"""
    m = re.match(r'^(\w+) (.*)$', t)
    if not m:
        return None
    mn, rest = m.groups()
    ops = [x.strip() for x in re.split(r',(?![^\[]*\])', rest)]
    if mn == 'push' and len(ops) == 1 and re.fullmatch(IMM, ops[0]):
        return int(ops[0], 0) & 0xffffffff, 'push'
    if len(ops) != 2 or not re.fullmatch(IMM, ops[1]):
        return None
    v = int(ops[1], 0) & 0xffffffff
    dst = ops[0]
    if mn == 'mov':
        if 'ptr' in dst:
            w = dst.split()[0]
            return v, 'st' + w[0]          # std / stw / stb
        if re.fullmatch(r'e[a-ds][xip]|e[sd]i|ebp', dst):
            return v, 'movr'
        return None
    if mn in ('cmp', 'add', 'sub', 'and', 'or', 'test'):
        return v, mn + ('m' if 'ptr' in dst else 'r')
    return None


def const_cands(f):
    regs = f['regs']
    texts = f['texts']
    units = f['units']
    bof = None
    out = collections.defaultdict(lambda: dict(sites=collections.Counter(), n=0, formed=False, reg=None, blocks=set()))
    for i, t in enumerate(texts):
        s = imm_sites(t)
        if s and s[1] != 'movr':
            v, c = s
            out[v]['sites'][c] += 1
            out[v]['n'] += 1
    formed_regs = set()
    for u in units:
        if u['kind'] != 'const':
            continue
        m = re.fullmatch(r'#(-?\d+)', u['role'])
        if not m:
            continue
        v = int(m.group(1)) & 0xffffffff
        c = out[v]
        c['formed'] = True
        c['reg'] = u['reg']
        c['n'] += u['nrefs'] - u['ndefs']
        c['sites']['viareg'] += u['nrefs'] - u['ndefs']
        formed_regs.add(u['reg'])
    nonconst = {u['reg'] for u in units if u['kind'] != 'const'}
    free = [r for r in regs if r not in nonconst]
    res = []
    for v, c in out.items():
        res.append(dict(v=v, n=c['n'], sites=dict(c['sites']), formed=c['formed'], reg=c['reg'], free=len(free),
                        nonconst=len(nonconst), calls=f['calls'], ninsn=f['ninsn'],
                        stores=sum(k for s, k in c['sites'].items() if s.startswith('st')),
                        cmpm=c['sites'].get('cmpm', 0), push=c['sites'].get('push', 0)))
    return res


def lea_cands(f):
    texts = f['texts']
    units = f['units']
    thisu = [u for u in units if u['role'] == 'this']
    if not thisu:
        return []
    tr = thisu[0]['reg']
    out = collections.defaultdict(lambda: dict(n=0, formed=False))
    for t in texts:
        m = re.fullmatch(r'lea (e\w\w), \[%s \+ (0x[0-9a-f]+|\d+)\]' % tr, t)
        if m:
            out[int(m.group(2), 0)]['n'] += 1
    for u in units:
        m = re.fullmatch(r'lea:this\+0x([0-9a-f]+)', u['role'])
        if m:
            c = out[int(m.group(1), 16)]
            c['formed'] = True
            c['n'] += u['nrefs'] - 1
            c['xcall'] = u['xcall']
    nonthis = {u['reg'] for u in units if not u['role'].startswith('lea:this') and u['role'] != 'this'}
    return [dict(v=k, n=c['n'], formed=c['formed'], free=len([r for r in f['regs'] if r not in nonthis and r != tr]))
            for k, c in out.items()]


def pr(rows, pred):
    tp = sum(1 for r in rows if r['formed'] and pred(r))
    fp = sum(1 for r in rows if not r['formed'] and pred(r))
    fn = sum(1 for r in rows if r['formed'] and not pred(r))
    p = tp / (tp + fp) if tp + fp else 0
    rc = tp / (tp + fn) if tp + fn else 0
    return tp, fp, fn, p, rc


PRED = {
    # constants: VC6 forms a register constant for a value used at >= 3 memory-store/compare/push sites when a
    # callee-saved register is left over by the variables (counts are of sites after CSE: one per instruction)
    'const:n>=2': lambda r: r['n'] >= 2,
    'const:n>=3': lambda r: r['n'] >= 3,
    'const:n>=4': lambda r: r['n'] >= 4,
    'const:n>=3&free': lambda r: r['n'] >= 3 and r['free'] >= 1,
    'const:n>=4&free': lambda r: r['n'] >= 4 and r['free'] >= 1,
    'const:st+cmpm>=3&free': lambda r: r['stores'] + r['cmpm'] + r['sites'].get('viareg', 0) >= 3 and r['free'] >= 1,
    'lea:n>=2': lambda r: r['n'] >= 2,
    'lea:n>=3': lambda r: r['n'] >= 3,
    'lea:n>=2&free': lambda r: r['n'] >= 2 and r['free'] >= 1,
    'lea:n>=3&free': lambda r: r['n'] >= 3 and r['free'] >= 1,
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('feat')
    ap.add_argument('--split', default='all')
    ap.add_argument('-v', action='store_true')
    a = ap.parse_args()
    d = pickle.load(open(a.feat, 'rb'))
    rows = collections.defaultdict(list)
    for addr, f in d.items():
        if f.get('asm'):
            continue
        h = held_out(f['unit'])
        if a.split == 'test' and not h or a.split == 'train' and h:
            continue
        for r in const_cands(f):
            r['addr'] = addr
            r['sym'] = f['sym']
            rows['const' if r['v'] == 0 else 'constK'].append(r)
        for r in lea_cands(f):
            r['addr'] = addr
            r['sym'] = f['sym']
            rows['lea'].append(r)
    for kind, rs in rows.items():
        print('==', kind, 'candidates', len(rs), 'formed', sum(r['formed'] for r in rs))
        tab = collections.defaultdict(lambda: [0, 0])
        for r in rs:
            key = (min(r['n'], 12), min(r['free'], 2))
            tab[key][r['formed']] += 1
        print('  n  free: not-formed formed')
        for k in sorted(tab):
            if sum(tab[k]) >= 3:
                print('  %2d %d : %5d %5d  %.2f' % (k[0], k[1], tab[k][0], tab[k][1], tab[k][1] / sum(tab[k])))
        for name, p in PRED.items():
            if name.split(':')[0] != kind[:5].rstrip('K') and not (kind == 'constK' and name.startswith('const')):
                continue
            tp, fp, fn, P, R = pr(rs, p)
            print('  %-24s tp %4d fp %4d fn %4d precision %.3f recall %.3f' % (name, tp, fp, fn, P, R))




# ------------------------------------------------------------------------------------- integrated formation model
import model as M


def pseudo_const(f, v, sites, real):
    """a constant candidate built the same way whether or not VC6 formed it: references = its register-capable
    sites (immediates and the uses of its register), live range = first to last site (linear)"""
    bof = f['bof']
    refs = sorted(set(sites))
    lo, hi = refs[0], refs[-1]
    if real is not None:
        lo = min(lo, real['lo'])
    live = set(range(lo, hi + 1))
    rb = collections.Counter(bof[i] for i in refs)
    texts = f['texts']
    xcall = any(texts[i].startswith('call') and (i + 1) in live for i in live)
    excl = set()
    for i in live:
        t = texts[i]
        if t.startswith('rep ') or t.split(' ')[0] in ('movsd', 'movsb', 'stosd', 'stosb'):
            excl |= {'esi', 'edi'}
    return dict(reg=real['reg'] if real else None, kind='const', role='#%d' % v, refb=dict(rb),
                liveb=sorted({bof[i] for i in live} - set(rb)), nrefs=len(refs) + 1, nlive=len(live), first=lo,
                firstb=bof[lo], lo=lo, hi=hi, xcall=xcall, byte=False, excl=sorted(excl), bytel=False, ndefs=1,
                firstuse=refs[0], firstuseb=bof[refs[0]], ncalls=0, fixed=False, line=None, livei=sorted(live),
                refs=refs, _pseudo=True, _formed=real is not None, _v=v)


SITE0 = {'push', 'std', 'stw', 'stb', 'cmpm', 'cmpr', 'test0'}
SITEK = set(os.environ.get('CF_SITEK', 'push,std,stw,stb,cmpm,cmpr').split(','))


def const_sites(f):
    sites = collections.defaultdict(list)
    for i, t in enumerate(f['texts']):
        m = re.fullmatch(r'test (e\w\w), (e\w\w)', t)
        if m and m.group(1) == m.group(2):
            sites[0].append(i)
            continue
        s = imm_sites(t)
        if s and s[1] in (SITE0 if s[0] == 0 else SITEK):
            sites[s[0]].append(i)
    real = {}
    for u in f['units']:
        if u['kind'] != 'const':
            continue
        m = re.fullmatch(r'#(-?\d+)', u['role'])
        if not m:
            continue
        v = int(m.group(1)) & 0xffffffff
        real[v] = u
        defs = set()
        sites[v] += [i for i in u['refs'] if i not in (u['first'],)]
    return sites, real


GW = float(os.environ.get('CF_GW', '0.8'))   # weight of a [reg+disp] store against an absolute one
GATE = float(os.environ.get('CF_GATE', '4'))


def store_weight(f, i):
    """the formation-gate weight of a memory store at instruction i: absolute or absolute+index 1, through a base
    register GW (probes z_grid5: globals alone form from 4 stores, any base-register store moves it to 5), times
    2^loop depth (z_grid3)"""
    t = f['texts'][i]
    m = re.match(r'mov (?:dword|word|byte) ptr \[([^\]]*)\]', t)
    if not m:
        return 0
    addr = m.group(1)
    base = re.match(r'(e\w\w)( [-+]|$)', addr)
    w = GW if base else 1.0
    d = f['blocks'][f['bof'][i]]['depth']
    return w * 2 ** min(d, 5)


def gate_of(f, v, sites, real):
    g = 0.0
    for i in set(sites):
        g += store_weight(f, i)
    return g


def form_sim(f, P, nmin=2):
    """-> list of (value, formed, predicted register or 'mem', score) for every constant candidate"""
    if f.get('bof') is None:
        return []
    sites, real = const_sites(f)
    base = [u for u in f['units'] if not (u['kind'] == 'const' and re.fullmatch(r'#(-?\d+)', u['role']))]
    cands = []
    for v, ss in sites.items():
        if len(set(ss)) >= nmin:
            u = pseudo_const(f, v, ss, real.get(v))
            u['_gate'] = gate_of(f, v, ss, real.get(v))
            cands.append(u)
    if not cands:
        return []
    U = base + cands
    n = len(U)
    lives = [set(u['livei']) for u in U]
    inter = [[j for j in range(n) if j != i and lives[i] & lives[j]] for i in range(n)]
    g = dict(f, units=U, inter=inter)
    pred = M.simulate(g, P)
    return [(u['_v'], u['_formed'], p, u['_s'], u['nrefs'] - 1, u['xcall'], u['_gate']) for u, p in zip(U, pred) if u.get('_pseudo')]


MODE = os.environ.get('CF_MODE', 'sim')


def form_main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('feat')
    ap.add_argument('--model', default=M.DEFAULT)
    ap.add_argument('--fit', action='store_true')
    a = ap.parse_args(argv)
    F = pickle.load(open(a.feat, 'rb'))
    P = M.params(a.model)
    rows = {'train': [], 'test': []}
    for addr, f in F.items():
        if f.get('asm'):
            continue
        sp = 'test' if held_out(f['unit']) else 'train'
        for r in form_sim(f, P):
            rows[sp].append((addr,) + r)

    def evalr(rs, T, N, zero_only=None):
        tp = fp = fn = 0
        for addr, v, formed, p, s, nr, xc, g in rs:
            if zero_only is not None and (v == 0) != zero_only:
                continue
            if MODE == 'gate':
                pr_ = g >= GATE and xc
            elif MODE == 'gatesim':
                pr_ = g >= GATE and xc and p != 'mem'
            else:
                pr_ = p != 'mem' and s >= T and nr >= N
            tp += formed and pr_
            fp += (not formed) and pr_
            fn += formed and not pr_
        P_ = tp / (tp + fp) if tp + fp else 0
        R_ = tp / (tp + fn) if tp + fn else 0
        return tp, fp, fn, P_, R_, (2 * P_ * R_ / (P_ + R_) if P_ + R_ else 0)
    best = None
    for T in [0, 1, 2, 3, 4, 5, 6, 8, 10, 12, 16, 20, 24, 32]:
        for N in range(2, 9):
            r = evalr(rows['train'], T, N)
            if best is None or r[5] > best[0]:
                best = (r[5], T, N)
    _, T, N = best
    print('fit on train: score >= %s and sites >= %s (F1 %.3f)' % (T, N, best[0]))
    for sp in ('train', 'test'):
        for zo, lab in ((None, 'all'), (True, 'zero'), (False, 'K!=0')):
            tp, fp, fn, P_, R_, F1 = evalr(rows[sp], T, N, zo)
            print('  %-5s %-5s candidates %5d formed %4d  tp %4d fp %4d fn %4d precision %.3f recall %.3f F1 %.3f' % (
                sp, lab, sum(1 for r in rows[sp] if zo is None or (r[1] == 0) == zo),
                sum(1 for r in rows[sp] if r[2] and (zo is None or (r[1] == 0) == zo)), tp, fp, fn, P_, R_, F1))
    # baseline: the count threshold alone
    for N in (3, 4, 6, 8):
        for sp in ('train', 'test'):
            tp, fp, fn, P_, R_, F1 = evalr([(x[0], x[1], x[2], 'esi', 99, x[5], x[6], x[7]) for x in rows[sp]], 0, N)
            print('  baseline sites>=%d %-5s precision %.3f recall %.3f F1 %.3f' % (N, sp, P_, R_, F1))
    return rows, T, N


if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'form':
    form_main(sys.argv[2:])
    sys.exit(0)


if __name__ == '__main__':
    main()
