#!/usr/bin/env python3
"""model.py FEATURES.pkl [--model NAME[,NAME..]] [--split test|train|all] [--by kind|reg|size] [--fails N]
Callee-saved assignment predictor (MATCHING_GUIDE 2.7 rules 2, 4, 4b, 4c, 4e, 4f, 4j, G1, class constraints) run as
a full simulation: units are served in model priority order and each takes the first of esi, edi, ebx (, ebp)
that is not excluded for it and not held by an interfering unit served earlier (rule 2/4e). The predicted
register of every unit is compared with the listing's; errors cascade, so this is stricter than candset's
rank-constraint census.

Split: held-out units are those whose name hashes to 0 mod 5 (unit-level, so a TU's idioms never leak into the
test set); `--split train` is the rest. Models are named priority keys (see PRIORITY)."""
import sys, os, re, pickle, argparse, collections, zlib, functools

REGS = ('esi', 'edi', 'ebx', 'ebp')


def held_out(unit):
    return zlib.crc32(unit.encode()) % 5 == 0


# ----------------------------------------------------------------------------------------------------- scoring
def score(f, u, P):
    """rule 4 (n_b * 2^depth per reference, case blocks half) and 4b (half of every live-through block's weight)"""
    nbk = f['_nbk']
    blocks = f['blocks']
    sc = 0.0
    for b, k in u['refb'].items():
        bl = blocks[b]
        w = (nbk.get(b, 1) if P['nb'] else 1) * P['dbase'] ** bl['depth'] * (0.5 if bl['case'] and P['case'] else 1)
        sc += k * w
    if P['pen']:
        for b in u['liveb']:
            if nbk.get(b):
                bl = blocks[b]
                sc -= P['pen'] * (nbk[b] if P['nb'] else 1) * P['dbase'] ** bl['depth']
    if u['kind'] == 'const':
        sc *= P['constw']
    if P['norm']:
        sc = sc / (len(u['refb']) + len(u['liveb'])) ** P['norm']
    return sc


def prep(f, P):
    nbk = collections.Counter()
    cand = collections.defaultdict(set)
    for k, u in enumerate(f['units']):
        for b in u['refb']:
            cand[b].add(('u', k))
    if P['slots']:
        for h in f['homes']:
            for b in h['refb']:
                cand[b].add(('s', h['slot']))
    f['_nbk'] = {b: len(c) for b, c in cand.items()}
    for u in f['units']:
        u['_s'] = score(f, u, P)


def better(a, b, P):
    """does a outrank b"""
    if P['key'] == 'first':
        return a['first'] < b['first']
    if P['key'] == 'len':
        return (a['nlive'], -a['first']) > (b['nlive'], -b['first'])
    if P['callfirst'] and a['xcall'] != b['xcall']:
        return a['xcall']
    if P['cfrefs'] and not a['xcall'] and not b['xcall']:
        if a['nrefs'] != b['nrefs']:
            return a['nrefs'] > b['nrefs']
        if a['nlive'] != b['nlive']:
            return a['nlive'] > b['nlive']
    if a['_s'] != b['_s']:
        return a['_s'] > b['_s']
    if P['tie'] == 'use':
        if a['firstuseb'] != b['firstuseb']:
            return a['firstuseb'] > b['firstuseb']
        if a['kind'] == 'const' and b['kind'] == 'const':
            return a['firstuse'] > b['firstuse']
        return a['firstuse'] < b['firstuse']
    if P['tie'] == 'use0':
        return a['firstuse'] < b['firstuse']
    if a['firstb'] != b['firstb']:
        return a['firstb'] > b['firstb']
    if a['kind'] == 'const' and b['kind'] == 'const':
        return a['first'] > b['first']
    return a['first'] < b['first']


DEFAULT = 'candset+constw=0.5+tie=use'
BASE = dict(tie='def', norm=0.0, key='', nb=1, dbase=2, case=1, pen=0.5, constw=1.0, slots=1, callfirst=1, cfrefs=1, bytepref=1, order='sort')
PRIORITY = {
    'rule4': dict(callfirst=0, cfrefs=0, pen=0),
    'rule4b': dict(callfirst=0, cfrefs=0),
    'candset': dict(),
    'refs': dict(nb=0, pen=0, callfirst=0, cfrefs=0, dbase=1),
}


def simulate(f, P):
    """-> predicted register per unit"""
    prep(f, P)
    U = f['units']
    regs = f['regs']
    idx = list(range(len(U)))
    cmp = lambda i, j: -1 if better(U[i], U[j], P) else (1 if better(U[j], U[i], P) else 0)
    idx.sort(key=functools.cmp_to_key(cmp))
    pred = [None] * len(U)
    for i in idx:
        if U[i]['fixed']:
            pred[i] = U[i]['reg']  # precoloured by a string instruction
    for i in idx:
        if pred[i]:
            continue
        u = U[i]
        held = {pred[j] for j in f['inter'][i] if pred[j]}
        cands = [r for r in regs if r not in u['excl'] and r not in held]
        if u['byte']:
            cands = [r for r in cands if r == 'ebx']
        r = cands[0] if cands else 'mem'
        # 4j: under /Oy a non-byte unit whose first free register is ebx leaves it to an interfering lower byte unit
        if P['bytepref'] and r == 'ebx' and 'ebp' in cands and not u['byte']:
            if u['bytel'] or any(U[j]['byte'] and pred[j] is None for j in f['inter'][i]):
                r = 'ebp'
        pred[i] = r
    return pred


def run(F, P, addrs):
    tot = ok = 0
    fok = fn = 0
    byk = collections.defaultdict(lambda: [0, 0])
    fails = []
    for a in addrs:
        f = F[a]
        if not f['units']:
            continue
        pred = simulate(f, P)
        good = True
        for u, p in zip(f['units'], pred):
            if u['fixed']:
                continue
            tot += 1
            hit = p == u['reg']
            ok += hit
            k = u['kind']
            byk[k][0] += hit
            byk[k][1] += 1
            good &= hit
        fn += 1
        fok += good
        if not good:
            fails.append(a)
    return dict(units=(ok, tot), funcs=(fok, fn), kinds=dict(byk), fails=fails)


def load(path, split):
    F = pickle.load(open(path, 'rb'))
    F = {a: f for a, f in F.items() if not f.get('asm')}
    if split == 'test':
        return F, [a for a in sorted(F) if held_out(F[a]['unit'])]
    if split == 'train':
        return F, [a for a in sorted(F) if not held_out(F[a]['unit'])]
    return F, sorted(F)


def params(name):
    P = dict(BASE)
    for part in name.split('+'):
        if part in PRIORITY:
            P.update(PRIORITY[part])
        elif '=' in part:
            k, v = part.split('=')
            P[k] = v if isinstance(BASE[k], str) else (float(v) if isinstance(BASE[k], float) else (int(v) if v.lstrip('-').isdigit() else float(v)))
    return P


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('features')
    ap.add_argument('--model', default='rule4,rule4b,candset,' + DEFAULT)
    ap.add_argument('--split', default='all')
    ap.add_argument('--fails', type=int, default=0)
    a = ap.parse_args()
    F, addrs = load(a.features, a.split)
    for name in a.model.split(','):
        r = run(F, params(name), addrs)
        ok, tot = r['units']
        fo, fn = r['funcs']
        print('%-40s units %5d/%5d %5.1f%%  functions all-right %4d/%4d %5.1f%%  | %s' % (
            name, ok, tot, 100.0 * ok / tot, fo, fn, 100.0 * fo / fn,
            ' '.join('%s %.0f%%(%d)' % (k, 100.0 * v[0] / v[1], v[1]) for k, v in sorted(r['kinds'].items()))))
        for x in r['fails'][:a.fails]:
            f = F[x]
            print('  FAIL %08X %s %s' % (x, f['unit'], f['sym'][:50]))


if __name__ == '__main__':
    main()
